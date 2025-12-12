#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <random>
#include <cstdio>
#include "Grid.h"
#include "R1279.hpp" // Required for the main generator

using namespace std;

const int t_max = 1e6;    // Monte Carlo steps
const int t_measure = 1; // Measurement frequency
float init_mgt = 0.5f;
const double temperature = 4.0f;

int main(int argc, char *argv[])
{
    // 1. Setup Parameters
    int n = 20; // Grid size
    /* if (argc > 1) n = atoi(argv[1]); */
    printf("N = %d\n", n);

    // 2. Setup Random Number Generator
    // We use a specific seed for reproducibility
    uint32_t seed1 = 1946402705;
    R1279 generator(seed1);

    // 3. Setup Distributions
    // These now work because R1279 complies with standard C++ requirements
    uniform_int_distribution<int> i_distribution(0, n - 1);
    uniform_real_distribution<double> r_distribution(0.0, 1.0);

    // 4. Initialize Grid
    // Pass the same seed (or a different one) to the Grid's internal generator
    Grid grid(n, seed1);
    grid.initialize(init_mgt);
  

    // 5. Setup Output Files
    string file_epp = "epp_data_" + to_string(n) + "_" + to_string(temperature) + ".csv";
    FILE *epp_data = fopen(file_epp.c_str(), "w");
    
    string file_mag= "mag_data"+ to_string(n) + "_" + to_string(temperature) + ".csv";
    FILE *magnetization_data = fopen(file_mag.c_str(), "w");


    //LUT
    std::vector<double> w(17, 0.0);
    for (int de = -8; de <= 8; de += 4)
    {
        if (de <= 0)
            w[de + 8] = 1.0;
        else
            w[de + 8] = std::exp(-de / temperature);
    }

    // 6. Simulation Loop
    auto start = chrono::high_resolution_clock::now();
    int count=0;
    for (int t = 0; t < t_max; t++)
    {
        // One Monte Carlo Step (N^2 flip attempts)
        for (int try_ = 0; try_ < n * n; try_++)
        {

            // Generate random coordinates
            int x = i_distribution(generator);
            int y = i_distribution(generator);

            // Metropolis / Glauber dynamics
            double deltaE = grid.deltaE(x, y);

            // Calculate acceptance probability
            double p = exp(-deltaE / temperature);
            if (p > 1.0)
                p = 1.0;

            // Accept or reject
            if (r_distribution(generator) < w[deltaE + 8])
            {
                grid.set(x, y, -grid.get(x, y)); count++;
            }
        }

         if ((t % t_measure == 0)&&(t>1e3)) {
            //fprintf(magnetization_data, "%f\n",  grid.magnetization());
            fprintf(epp_data, "%f\n", grid.energy() / (n * n));
        }
        
    }

    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = end - start;

    fprintf(stdout, "Elapsed time: %f seconds\n", elapsed.count());
    fprintf(stdout, "Final energy per particle: %f\n", grid.energy() / (n * n));

    fprintf(stdout, "Flips per second %f\n", pow(n,2)*t_max / elapsed.count());

    fclose(magnetization_data);
    fclose(epp_data);

    return 0;
}