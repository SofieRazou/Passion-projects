#include<iostream>
#include<string>
#include<map>
#include<sstream>
#include <algorithm>
#include <unordered_set>
#include <vector>
using namespace std;


static map<string, string> op2kind = {
            {"lw", "r"},
            {"sw", "r"},
            {"add", "r"},
            {"sub", "r"},
            {"sll", "r"},
            {"srl", "r"},
            {"j", "J"},
            {"ja", "J"},
            {"addi", "I"}};

//define 0 = temp, 1= saved kinda register, 2= $ra
static map<string, int> regs = {
        {"t0", 0},
        {"t1", 0},
        {"t2", 0},
        {"t3", 0},
        {"t4", 0},
        {"t5", 0},
        {"t6", 0},
        {"t7", 0},
        {"t8", 0},
        {"t9", 0},
        {"s0", 1},
        {"s1", 1},
        {"s2", 1},
        {"s3", 1},
        {"s4", 1},
        {"s5", 1},
        {"s6", 1},
        {"s7", 1},
        {"s8", 1},
        {"ra", 2}};


bool isNum(string word){
    if (word.empty())
            return false;

        int start = 0;

        if (word[0] == '-' || word[0] == '+')
            start = 1;

        if (start == word.size())
            return false;

        for (int i = start; i < word.size(); i++) {
            if (word[i] < '0' || word[i] > '9')
                return false;
        }

        return true;
}

class instruction{
    public: 

        //instruction constructor
        instruction(){
            rs = "";
            rd = "";
            rt = "";
            shamt = 0;
            idx = 0;
        }

        void setIndex(int i){
            idx = i;
        }

        int getIndex() const{
            return idx;
        }

        void setCode(string new_code){
            this->code = new_code;
        }

        string getCode() const{
            return this->code;
        }

         void setRegs(string reg1, string reg2, string reg3) {
            this->rs = reg1;
            this->rd = reg2;
            this->rt = reg3;
        }

        vector<string> getRegs()const {
            return {rs, rt, rd};
        }
        void setShift(int nshift){
            this->shamt = nshift;
        }

         int getShift()const {
            return this->shamt;
        }

        //print out method for instruction checking and semantics 
        friend ostream& operator<<(ostream& out, const instruction& instr){
            out<<"Instruction no"<<instr.idx<<" with opcode: "<<instr.getCode()<<endl;
            out<<"Rs: "<<"$"<<instr.getRegs()[0]<<endl;
      
            out<<"Rt: "<<"$"<<instr.getRegs()[1]<<endl;
            if(instr.getCode()=="srl" || instr.getCode() == "sll"){
                out<<"Shamt: "<<instr.getShift()<<endl; 
            }
            else {
                if(instr.getCode() == "lw" || instr.getCode() == "sw")
                    cout<<"";
                else 
                    out<<"Rd: "<<"$"<<instr.getRegs()[2]<<endl;
            }
            return out;
        }

    private:
        string code;
        string rs, rd, rt;
        int shamt;
        int idx;
};

struct DepNode{
        instruction instr;
};


class DepGraph{
    public:
        DepGraph(int num_instr, const vector<DepNode>& depNodes)
            : n(num_instr), adj(num_instr), nodes(depNodes) {}

        void makeDep(const instruction& instr1, const instruction& instr2){
            vector<string> regs1 = instr1.getRegs();
            unordered_set<string> s;

            for(const string& reg : regs1){
                if(!reg.empty())
                    s.insert(reg);
            }

            for(const string& reg : instr2.getRegs()){
                if(!reg.empty() && s.count(reg)){
                    int first = instr1.getIndex();
                    int second = instr2.getIndex();
                    if(first >= 0 && first < n && second >= 0 && second < n)
                        adj[second].push_back(first);
                    return;
                }
            }
        }

        void createDeps(){
            for(int i = 0; i < n; i++){
                for(int j = i + 1; j < n; j++)
                    makeDep(nodes[i].instr, nodes[j].instr);
            }
        }

        bool depExists(const DepNode& n1, const DepNode& n2){
            
        }

        vector<int> findPath(){
              this->createDeps();
              for(int i = 0; i < n; i++){
                for(int j = i + 1; j < n; j++)
                    
            }

        
        }

        vector<DepNode> getNodes() const{
            return nodes;
        }

    private:
        int n;
        vector<vector<int>> adj;
        vector<DepNode> nodes;  vector<DepNode> nodes; 
      
};


void readInstr(vector<instruction>& prog, int n){

    for(int i=0;i<n;i++){
        string s, word, code;
        string rs, rd, rt;
        getline(cin, s);

        replace(s.begin(), s.end(), ',', ' ');
        istringstream w(s);
    
        w>>code;
        prog[i].setIndex(i);
        prog[i].setCode(code);
        int num_regs_arg = 0; 

        while(w>>word){
        
            if(word.find("$")!= string::npos){ 
                word.erase(0,1);
                //setting rs reg 
                switch(num_regs_arg){
                case 0: {
                    rs = word; 
                    break;
                }
                //setting rt reg 
                case 1: {
                    rt = word;
                    break;
                }
                //setting rd reg 
                case 2:{
                    rd = word;
                    break;
                }
            }
            num_regs_arg++;  
        
            }  
            if(isNum(word)){
                prog[i].setShift(stoi(word));
            }
        }
        if(code == "lw" || code == "sw"){
            rt.erase(0,2);
            rt.pop_back();
        }
        prog[i].setRegs(rs, rd, rt);  
        cout<<prog[i];
    }
}


int main(){
    int n; // num of instructions 
    cout<<"Please enter number of programme instructions\n";
    cin>>n;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    vector<instruction> prog(n);
    
    readInstr(prog, n);
    return 0;
}