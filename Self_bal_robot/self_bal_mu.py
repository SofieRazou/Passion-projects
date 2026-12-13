import mujoco as mj
import mujoco.viewer
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import time



xml_path  = "/Users/sofia/Desktop/bal_car_project/bal_car.xml"
plot_path = "/Users/sofia/Desktop/bal_car_project/bal_models"
FPS = 60
dt = 1/FPS
T_sim = 100
theta_ref = 0
theta_max = np.pi/4
omega_d = 1 #distrubance frequency
A_d = 2

#controller and safety parameters
Kp = 92.8756968401945
Ki = 21.5307974309831
Kd = 30.1505044914206

K = [Kp, Ki, Kd]


a1 = 2
a2 = 2
theta_max = np.pi/2

#cart parameters
J = 1
m = 1.9
g = 9.81
l = 0.148

physics = [m, g, l, J]


def safety_filter(model, data,phi_params, a1, a2, theta_max, tau_in):
    x1 = data.qpos[0]
    x2 = data.qvel[0]

    m = phi_params[0]
    g = phi_params[1]
    l = phi_params[2]
    J = phi_params[3]
    h_plus = theta_max -x1
    h_minus = theta_max + x1

    psi_plus = -x2 + a1*h_plus
    psi_minus  = x2 + a1*h_minus

    u_max = -m*g*l*np.sin(x1) - J*a1*x2 + J*a2*psi_plus

    u_min = -m*g*l*np.sin(x1) - J*a1*x2 + J*a2*psi_minus

    u_safe = min(max(tau_in, u_min), u_max)
    return u_safe


def swing_joint(model, data, u0, t):

    omega = 0.02
    data.ctrl[0] = 0.002*np.sin(omega*t) + u0
    mj.mj_step(model, data)
      

def controller(model, data, theta_ref, dt, prev_e):
    de = 0
    ie = 0
    theta = data.qpos[0]
    e = theta_ref  - theta
    de  = (
         0.0 if prev_e is None
         else (e-prev_e) /dt
    )
    ie += e*dt
    E = [e, ie, de]
    tau = np.matmul(K, E)
    data.ctrl[0] = tau
    mj.mj_step(model, data)
    return e, tau 

def plot_ctrl(tau_history, e_history, t_history):
    plt.figure(figsize=(10, 5))
    plt.plot(t_history, tau_history)
    plt.title("Tau-Time plot for open-loop swinging")
    plt.xlabel("t(s)")
    plt.ylabel("T(Nm)")
    plt.grid(True)
    plt.savefig("torque.png", dpi=300, bbox_inches="tight")

    plt.figure(figsize=(10, 5))
    plt.plot(t_history, e_history)
    plt.title("Trackng error VS time plot for closed-loop swinging")
    plt.xlabel("t(s)")
    plt.ylabel("e(rad)")
    plt.grid(True)
    plt.savefig("error.png", dpi=300, bbox_inches="tight")

def main():
    model = mj.MjModel.from_xml_path(str(xml_path))
    data  = mj.MjData(model)
    tau_his = []
    e_his = []
    t_his = []

    #perturbation initial
    data.qpos[0] = np.pi/3
    data.qvel[0] = 0.0
    prev_e = 0.0
    mj.mj_forward(model, data)
    with mj.viewer.launch_passive(
            model,
            data,
            show_left_ui = True,
            show_right_ui = True
        ) as viewer: 

            
            # while viewer.is_running() and data.time<T_sim:
            while viewer.is_running():
                start = time.perf_counter()
                t = data.time
                with viewer.lock():
                     while data.time-t<dt:
                        #  swing_joint(model, data, 0.0, t)
                         e, tau_out = controller(model, data,theta_ref, dt, prev_e)
                         e_his.append(e)
                         prev_e = e
                         tau_in = tau_out 
                         data.qfrc_applied[0] = A_d*np.sin(omega_d*t)
                         tau_out = safety_filter(model, data, physics,  a1, a2, theta_max, tau_in)
                         tau_his.append(tau_out)
                         t_his.append(t)
                
                viewer.sync()
                elapsed = time.perf_counter() - start
                time.sleep(max(0, dt - elapsed))

    
    
    print("Simulation gracefully handled")
    plot_ctrl(tau_his, e_his, t_his)
    print("Plot of control input vs time saved")

if __name__ == "__main__":
    main()