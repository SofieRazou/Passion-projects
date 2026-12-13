stlPath = '/Users/sofia/Desktop/bal_car_project/bal_models/bal_car_exp.stl';

xmlPath = '/Users/sofia/Desktop/bal_car_project/bal_models/bal_car_model.xml';

fid = fopen(xmlPath, 'w');

fprintf(fid, '<mujoco model="balancing_car">\n');

fprintf(fid, '  <compiler angle="radian"/>\n');
fprintf(fid, '  <option timestep="0.001" gravity="0 0 -9.81"/>\n');

fprintf(fid, '  <asset>\n');
fprintf(fid, '    <mesh name="car_mesh" file="%s" scale="1 1 1"/>\n', stlPath);
fprintf(fid, '  </asset>\n');

fprintf(fid, '  <worldbody>\n');

fprintf(fid, '    <geom name="floor" type="plane" size="5 5 0.1"/>\n');

fprintf(fid, '    <body name="car" pos="0 0 0.5">\n');
fprintf(fid, '      <freejoint/>\n');
fprintf(fid, '      <geom type="mesh" mesh="car_mesh" mass="1" rgba="0.3 0.5 0.8 1"/>\n');
fprintf(fid, '    </body>\n');

fprintf(fid, '  </worldbody>\n');
fprintf(fid, '</mujoco>\n');

fclose(fid);

disp('MuJoCo XML successfully created.');