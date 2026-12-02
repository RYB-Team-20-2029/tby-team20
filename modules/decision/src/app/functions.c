// Echte versie
#include <stdio.h>
//#include "../variables.h"

#define DROP_MIN 4.0f
#define PANIC 25.0f

int freq = 5, amp = 5;
int k = 9;

int done = 0; //flag to indicate that the program has found a solution. set to 1 when it is found.

int runmatrix[5][5] = { [0][0] = 1, [4][4] = 9 };
int flagmatrix[5][5] = {0}; //this is where we keep track of problem cells. 

int pos_f = 5, pos_a = 5;
float prev_stress = 0;
int phase = 0; //0 == nothing; 1 == left attempt; 2 == up attempt; 3 == step back stress reset; 4 == panic;

//panic re-routing ints
int p_phase = 0; // 1 == left attempt; 2 == up attempt;
int p_k = 9; //used to re-navigate matrix through correct path after a panic jump

struct matrix_return {
    int amp;
    int freq;
};

/* Legacy input code for manual value entry. (DOES NOT WORK)
struct matrix_return inputs() {
void inputs(Globals *g) {
    printf("Please enter BPM (60-240): ");
    scanf("%f", &g->bpm);
    printf("Please enter volume (0-100%%): ");
    scanf("%f", &g->vol);
}
*/

    float s; // hopefully all functions can access s now

struct matrix_return stress_calculation(int bpm, int vol) {
    float p_bpm = ((float)(bpm - 60) / 180)*100; //convert bpm to percentage value, the (float) cast is necessary to avoid the division always resulting in 0
    float sbpm = 0.9*p_bpm + 10;
    float svol = vol*0.4 + 10;
    printf("%.1f\n", svol);
    printf("%.1f\n", sbpm);
    float s_avg;

    if (vol == 100.0) {
        s_avg = sbpm;
    }
    if (vol < 100.0) {
        s_avg = (svol + sbpm)/2;
    }
    
    if (s_avg <= 50) {
        s = s_avg;
    }
    if (s_avg > 50) {
        s = 50 + 2 * (s_avg - 50);
        if (s > 100) {
            s = 100;
        }
    }

    // Print out calculations and seperate stress levels to keep track 

    printf("Stress (overall): %.1f\n", s);
    printf("\nStress (BPM): %.1f  \nStress (Volume): %.1f\n", sbpm, svol);

    k = (s/100) * 9; //convert stress to k level (1-9)
    if (k < 1) {
        k = 1;
    }
    if (k > 9) {
        k = 9;
    }
    
    
    return (struct matrix_return) { .amp = s, .freq = k };
}


void step_back(void)
{
    runmatrix[pos_a - 1][pos_f - 1] = 0;  //erase k identifier from runmatrix 
    flagmatrix[pos_a - 1][pos_f - 1] = 1; //identify problem cell
    k++; //reset k level
            
    if(k > 9)//temporary error, will fix 
    {
        printf("Error: K level over 9\n");
        done = 1;
        return;
    }
              
    //run through matrix to find where previous step was (runmatrix[][] == k)
    printf("Step back occurred at F%d A%d\n", pos_f, pos_a);
    for(int a = 0; a < 5; a++)
    {
        for(int f = 0; f < 5; f++)
        {
            if(runmatrix[a][f] == k){
                pos_f = f+ 1;
                pos_a = a+ 1;
            }
        }
    }
    freq = pos_f;
    amp = pos_a;
    phase = 3;
}

struct matrix_return matrix_algorithm(int k, int matrix[5][5]) {
    if (phase == 0) //this is where we initiate a left attempt.
    {
        prev_stress = s; 
        freq = pos_f-1;
        amp = pos_a;
        phase = 1;
    }
    else if (phase ==3){ //stress reset from a step back
        prev_stress = s;
        if(pos_a > 1 && flagmatrix[pos_a - 2][pos_f - 1] == 0){
            freq = pos_f;
            amp = pos_a - 1;
            phase = 2; //try up from here
        }
        else{ 
            step_back();
        }
    }
    else if (phase == 4){ //panic jump
        if(p_k == k){
            prev_stress = s;
            if(p_phase == 1){
                if(pos_a > 1 && flagmatrix[pos_a - 2][pos_f - 1] == 0){ //up movement initiated
                    amp = pos_a-1;
                    freq = pos_f;
                    phase = 2;
                }
                else{//step back
                    step_back();
                    return (struct matrix_return){ .amp = amp, .freq = freq };
                }
                
            }
            if(p_phase == 2){
                step_back();
            }
        }
        else{
            p_k--;
            for(int a = 0; a < 5; a++)
            {
                for(int f = 0; f < 5; f++)
                {
                    if(runmatrix[a][f] == p_k){
                        freq = f + 1;
                        amp = a + 1;
                    }
                }
            }
        }
    }
    else
    {
        if(s < prev_stress - DROP_MIN) //movement attempt
        {
            pos_f = freq; //position officially changes
            pos_a = amp;
            k--;
            runmatrix[pos_a- 1][pos_f- 1] = k;
            prev_stress = s;
            
            if(pos_f == 1 && pos_a ==1){ //reached [0][0]
                done = 1;
                for(int a = 0; a < 5; a++) //print matrix with k levels
                {
                    for(int f = 0; f < 5; f++)
                    {
                        printf("%d ", runmatrix[a][f]);
                    }
                    printf("\n");
                }
                return (struct matrix_return){ .amp = amp, .freq = freq };
            }
            
            if(pos_f > 1 && flagmatrix[pos_a - 1][pos_f - 2] == 0){
                freq = pos_f-1;
                amp = pos_a;
                phase = 1;
            }
            else if(pos_a > 1 && flagmatrix[pos_a - 2][pos_f - 1] == 0){ //up movement initiated
                amp = pos_a-1;
                freq = pos_f;
                phase = 2;
            }
            else{//step back
                step_back();
                return (struct matrix_return){ .amp = amp, .freq = freq };
            }
        }
        else{
            if(s > prev_stress + PANIC) //panic jump
            {
                //flagmatrix[amp - 1][freq - 1] = 1; //panic cell identified, resetting all variables
                
                p_phase = phase; //identify phase that caused panic jump
                p_k = 9;
                
                freq = 5;
                amp = 5;
                phase = 4;
            }
            else{ 
                if(phase == 1 && pos_a >1 && flagmatrix[pos_a - 2][pos_f - 1] == 0){
                    amp = pos_a - 1;
                    freq = pos_f;
                    phase = 2;    
                }
                else{//step back
                    step_back();
                    return (struct matrix_return){ .amp = amp, .freq = freq };
                }
                
            }
            
        }
    }
    return (struct matrix_return) { .amp = amp, .freq = freq };
}