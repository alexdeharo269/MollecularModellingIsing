#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <omp.h> // OpenMP

#include "Grid.h"
#include "R1279.hpp"

using namespace std;

const int t_max = 1e3;
const int t_measure = 10;
const int n = 100;
const float init_mgt = 0.5f;

// Temperaturas a simular
const vector<double> temperatures = {2.0, 2.27, 2.6};

int main(int argc, char *argv[])
{
    // 1. Setup Files & Hardware info
    FILE *f_mag = fopen("magnetization_data.csv", "w");
    FILE *f_epp = fopen("epp_data.csv", "w");

    int max_threads = omp_get_max_threads();
    printf("N = %d\n", n);
    printf("Available cores: %d\n", max_threads);

    // Ajustar número de threads al tamaño del trabajo si es menor
    int num_tasks = temperatures.size();
    omp_set_num_threads(std::min(max_threads, num_tasks));

#pragma omp parallel
    {
#pragma omp single
        printf("Running on %d cores used.\n", omp_get_num_threads());
    }

    auto start_global = chrono::high_resolution_clock::now();

// 2. Parallel Loop over Temperatures
#pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < temperatures.size(); ++i)
    {
        double T = temperatures[i];

        // Local Data Storage (avoid I/O locking during simulation)
        vector<double> local_mag;
        vector<double> local_epp;
        local_mag.reserve(t_max / t_measure);
        local_epp.reserve(t_max / t_measure);

        // Unique seed per thread
        uint32_t seed = 1946402705 + omp_get_thread_num() * 12345;
        R1279 generator(seed);

        // Local Grid
        Grid grid(n, seed);
        grid.initialize(init_mgt);

        // Local Distribution & LUT
        uniform_int_distribution<int> i_dist(0, n - 1);
        uniform_real_distribution<double> r_dist(0.0, 1.0);

        vector<double> w(17, 0.0);
        for (int de = -8; de <= 8; de += 4)
        {
            w[de + 8] = (de <= 0) ? 1.0 : std::exp(-de / T);
        }

        // Simulation
        for (int t = 0; t < t_max; t++)
        {
            for (int try_ = 0; try_ < n * n; try_++)
            {
                int x = i_dist(generator);
                int y = i_dist(generator);
                double deltaE = grid.deltaE(x, y);

                // Metropolis Check
                // Note: p > 1.0 check implied by w structure for de <= 0
                if (r_dist(generator) < w[(int)deltaE + 8])
                {
                    grid.set(x, y, -grid.get(x, y));
                }
            }

            // Measurement
            if (t > 1000 && t % t_measure == 0)
            {
                local_mag.push_back(grid.magnetization());
                local_epp.push_back(grid.energy() / (double)(n * n));
            }
        }

// 3. Critical Section: Write to file
#pragma omp critical
        {
            printf("Finished T = %.3f on thread %d\n", T, omp_get_thread_num());

            // Header format: Blank line, then Temperature
            fprintf(f_mag, "\n%f\n", T);
            fprintf(f_epp, "\n%f\n", T);

            for (size_t k = 0; k < local_mag.size(); k++)
            {
                fprintf(f_mag, "%f\n", local_mag[k]);
                fprintf(f_epp, "%f\n", local_epp[k]);
            }
            fflush(f_mag); // Ensure write
            fflush(f_epp);
        }
    }

    auto end_global = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = end_global - start_global;

    printf("Total elapsed time: %f seconds\n", elapsed.count());
    fclose(f_mag);
    fclose(f_epp);

    return 0;
}