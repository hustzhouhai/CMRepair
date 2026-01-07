#ifndef TASK_HH
#define TASK_HH

#include <vector>
#include <cstdint>
#include <iostream>

using namespace std;

class Task 
{
    public:
        int16_t role; // the type of task, including 1: deploy cluster
        int16_t source;
        int16_t target;
        char rs_block[400];  // 1_2-3_4-
        char coefficient[100]; // 1-2-3-

        Task() : role(0), source(0), target(0){};
        ~Task() = default;
        Task(int16_t r, int16_t s, int16_t t): role(r), source(s), target(t){}

        vector<string> get_coeff_vector()
        {
            vector<string> rs_coeff_vec;
            string str = coefficient;
            if (str.length()==0)
                return rs_coeff_vec;
            int num = 0;
            for(int i=0; i<str.length(); i++)
                if (str[i] == '-')
                    num ++;
            for (int i=0; i<num; i++)
            {
                int loc = str.find('-');
                string coff = str.substr(0, loc);
                rs_coeff_vec.push_back(coff);
                str = str.substr(loc+1);
            }
            return rs_coeff_vec;
        }
        
        vector<string> get_block_vector()
        {
            vector<string> rs_block_vec;
            string str = rs_block;
            if (str.length()==0)
                return rs_block_vec;
            int num = 0;
            for(int i=0; i<str.length(); i++)
                if (str[i] == '-')
                    num ++;
            for (int i=0; i<num; i++)
            {
                int loc = str.find('-');
                string blockname = str.substr(0, loc);
                rs_block_vec.push_back(blockname);
                str = str.substr(loc+1);
            }
            return rs_block_vec;
        }

        void show_task()
        {
            cout << "role:" << role << endl;
            cout << "source:" << source << "  target:" << target << endl;
            vector<string> rs_block_vec = get_block_vector();
            if (rs_block_vec.size())
            {
                cout << "rs_block: ";
                for (int i=0; i<rs_block_vec.size(); i++)  
                    cout << rs_block_vec[i] << " ";
                cout <<endl;
            }
        }

};

#endif