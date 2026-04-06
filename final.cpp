    #include <vector>
    #include <string>
    #include <iostream>
    #include <map>
    #include <cstdio>
    #include <algorithm>
    #include <sstream>

    using namespace std;
    bool flag=0;
    vector<vector<char> > cube;     //cube modelling
    vector<char> direction;         //direction keeps track of the move to be done it stores either clockwise ='o' or anticlockwise='u' 
    vector<int> movevector;         //move vector stores the solution for the cube moves
    string res, moves;  
    void swapalg(vector<char> s)
    {
        swap(s[0], s[2]);
        swap(s[3], s[5]);
        swap(s[6], s[8]);

        swap(s[18], s[20]);
        swap(s[21], s[23]);
        swap(s[24], s[26]);

        swap(s[9], s[11]);
        swap(s[12], s[14]);
        swap(s[15], s[17]);

        swap(s[36], s[38]);
        swap(s[39], s[41]);
        swap(s[42], s[44]);

        swap(s[27], s[29]);
        swap(s[30], s[32]);
        swap(s[33], s[35]);

        swap(s[45], s[47]);
        swap(s[48], s[50]);
        swap(s[51], s[53]);

        for (int i = 9; i < 18; i++)
            swap(s[i], s[27 + i]);
        
        //placing the string obtained in the cube to show the string in opengl
        for (int i = 0; i < 6; i++)
        {
            for (int j = 0; j < 9; j++)
            {
                cube[i][j] = s[i * 9 + j];
            }
        }
    }
    void scancube()
    {
        FILE *fp;
        string calcube = "python color.py";
        int sys1 = system(calcube.c_str());

        //the above line calls the coloreader code which is used to extract each face of the cube
        //1)upper 2)right 3)front 4)down 5)left 6)back
        
        fp = fopen("input.txt", "r");
        char res[300];
        fscanf(fp, "%s", res);

        //arrange the string for passing it efficiently to the kociemba algorithm and for showing the cube in opengl effectively
        string s = res;
        swap(s[0], s[2]);
        swap(s[3], s[5]);
        swap(s[6], s[8]);

        swap(s[18], s[20]);
        swap(s[21], s[23]);
        swap(s[24], s[26]);

        swap(s[9], s[11]);
        swap(s[12], s[14]);
        swap(s[15], s[17]);

        swap(s[36], s[38]);
        swap(s[39], s[41]);
        swap(s[42], s[44]);

        swap(s[27], s[29]);
        swap(s[30], s[32]);
        swap(s[33], s[35]);

        swap(s[45], s[47]);
        swap(s[48], s[50]);
        swap(s[51], s[53]);

        for (int i = 9; i < 18; i++)
            swap(s[i], s[27 + i]);
        
        //placing the string obtained in the cube to show the string in opengl
        for (int i = 0; i < 6; i++)
        {
            for (int j = 0; j < 9; j++)
            {
                cube[i][j] = s[i * 9 + j];
            }
        }
    }


    void solver()
    {
        FILE *fp;
        /*cube = {
        {'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R'},	// UP - Red
        {'G', 'G', 'G', 'G', 'G', 'G', 'G', 'G', 'G'},	// RIGHT - Green
        {'W', 'W', 'W', 'W', 'W', 'W', 'W', 'W', 'W'},	// FRONT - White
        {'O', 'O', 'O', 'O', 'O', 'O', 'O', 'O', 'O'},	// DOWN - Orange
        {'B', 'B', 'B', 'B', 'B', 'B', 'B', 'B', 'B'},	// LEFT - Blue
        {'Y', 'Y', 'Y', 'Y', 'Y', 'Y', 'Y', 'Y', 'Y'}   // Back - Yellow
        };
        */
        // string addfile = "input2.txt";
        // int sys2 = system(addfile.c_str());
        string s = "";

        for (int i = 0; i < 6; i++)
        {
            for (int j = 0; j < 9; j++)
            {
                if (cube[i][j] == 'R')
                    s += "U";
                else if (cube[i][j] == 'G')
                    s += "L";
                else if (cube[i][j] == 'W')
                    s += "F";
                else if (cube[i][j] == 'O')
                    s += "D";
                else if (cube[i][j] == 'B')
                    s += "R";
                else
                    s += "B";
            }
        }
        //generating the kociemba string
        swap(s[0], s[2]);
        swap(s[3], s[5]);
        swap(s[6], s[8]);

        swap(s[18], s[20]);
        swap(s[21], s[23]);
        swap(s[24], s[26]);

        swap(s[9], s[11]);
        swap(s[12], s[14]);
        swap(s[15], s[17]);

        swap(s[36], s[38]);
        swap(s[39], s[41]);
        swap(s[42], s[44]);

        swap(s[27], s[29]);
        swap(s[30], s[32]);
        swap(s[33], s[35]);

        swap(s[45], s[47]);
        swap(s[48], s[50]);
        swap(s[51], s[53]);

        for (int i = 9; i < 18; i++)
            swap(s[i], s[27 + i]);
        //swapping left faces and right faces for the kociemba alteration
        if(flag){
            for (int i = 0; i < 54; i++)
            {
                if (s[i] == 'L')
                    s[i] = 'R';
                else if (s[i] == 'R')
                    s[i] = 'L';
            }
        }
        fp = fopen("input2.txt", "w");
        fprintf(fp, "%s", s.c_str());
        fclose(fp);
        string compile = "python solver.py";
        //running the solver code in python 
        int sys3 = system(compile.c_str());
        FILE *fp2;
        fp2 = fopen("output.txt", "r");
        char res[50000];
        //read the string or the solution which is done by kociemba in the python code
        while (fscanf(fp2, "%s", res) != EOF)
        {
            //
            string s = res;
            if (s.length() == 1)
            {
                direction.push_back('o');
                if (s[0] == 'R')
                    movevector.push_back(0);
                if (s[0] == 'L')
                    movevector.push_back(1);
                if (s[0] == 'U')
                    movevector.push_back(2);
                if (s[0] == 'D')
                    movevector.push_back(3);
                if (s[0] == 'F')
                    movevector.push_back(4);
                if (s[0] == 'B')
                    movevector.push_back(5);
            }
            else
            {
                if (s[1] == '2')
                {
                    direction.push_back('o');
                    direction.push_back('o');
                    for (int i = 0; i < 2; i++)
                    {
                        if (s[0] == 'R')
                            movevector.push_back(0);
                        if (s[0] == 'L')
                            movevector.push_back(1);
                        if (s[0] == 'U')
                            movevector.push_back(2);
                        if (s[0] == 'D')
                            movevector.push_back(3);
                        if (s[0] == 'F')
                            movevector.push_back(4);
                        if (s[0] == 'B')
                            movevector.push_back(5);
                    }
                }
                else
                {
                    direction.push_back('u');
                    if (s[0] == 'R')
                        movevector.push_back(0);
                    if (s[0] == 'L')
                        movevector.push_back(1);
                    if (s[0] == 'U')
                        movevector.push_back(2);
                    if (s[0] == 'D')
                        movevector.push_back(3);
                    if (s[0] == 'F')
                        movevector.push_back(4);
                    if (s[0] == 'B')
                        movevector.push_back(5);
                }
            }
        }

        // for (int i = 0; i < direction.size(); i++)  cout << direction[i] << " " << movevector[i] << endl;
    }

    int main(int argc, char **argv)
    {
        //initializing the cube
        cube.resize(6);
        char arr[6] = {'R', 'G', 'W', 'O', 'B', 'Y'};
        for (int i = 0; i < 6; i++)
        {
            for (int j = 0; j < 9; j++)
            {
                cube[i].push_back(arr[i]);
            }
        }
        /*cube = {
        {'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R'},	// UP
        {'G', 'G', 'G', 'G', 'G', 'G', 'G', 'G', 'G'},	// RIGHT
        {'W', 'W', 'W', 'W', 'W', 'W', 'W', 'W', 'W'},	// FRONT
        {'O', 'O', 'O', 'O', 'O', 'O', 'O', 'O', 'O'},	// DOWN
        {'B', 'B', 'B', 'B', 'B', 'B', 'B', 'B', 'B'},	// LEFT
        {'Y', 'Y', 'Y', 'Y', 'Y', 'Y', 'Y', 'Y', 'Y'}   // Back
        };
        */
    //defining the color of the cube
        scancube();
        solver();

    }