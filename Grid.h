#ifndef GRID_H
#define GRID_H

#include <vector>
#include <iostream>
#include <cmath>
#include <random>
#include <cstdio>
#include "R1279.hpp" // Ensure this file is in the same directory

using namespace std;

class Grid
{
private:
    using index = vector<int>::size_type;
    vector<vector<int>> grid;
    index size;
    R1279 generator; // Internal generator for initialization
    uniform_real_distribution<double> r_distribution;

public:
    // Constructor: Initialize R1279 with the seed
    Grid(index n, uint32_t seed)
        : size(n), generator(seed), r_distribution(0.0, 1.0)
    {
        grid.resize(n, vector<int>(n));
    }

    double magnetization()
    {
        double sum = 0;
        for (index i = 0; i < size; i++)
        {
            for (index j = 0; j < size; j++)
            {
                sum += grid[i][j];
            }
        }
        return sum / static_cast<double>(size * size);
    }

    double initialize(float init_mg)
    {
        // init_mg debe estar en [-1, 1]. Convertimos a probabilidad de spin UP (+1).
        // M = (N_up - N_down) / N  =>  p_up = (1 + M) / 2
        double p_up = (1.0 + init_mg) / 2.0;

        for (index i = 0; i < size; i++)
        {
            for (index j = 0; j < size; j++)
            {
                double s = r_distribution(generator);
                // Si init_mg es 1.0 (todo UP), p_up es 1.0.
                if (s < p_up)
                    grid[i][j] = 1;
                else
                    grid[i][j] = -1;
            }
        }
        return magnetization();
    }

    // Corregido: Bucles desde 0
    double energy()
    {
        double e = 0;
        for (index i = 0; i < size; i++)
        { // <-- CORREGIDO: i=0
            for (index j = 0; j < size; j++)
            { // <-- CORREGIDO: j=0
                e += grid[i][j] * (grid[(i + 1) % size][j] +
                                   grid[(i - 1 + size) % size][j] +
                                   grid[i][(j + 1) % size] +
                                   grid[i][(j - 1 + size) % size]);
            }
        }
        return -0.5 * e; // El factor 0.5 corrige el doble conteo de pares. Correcto.
    }

    double deltaE(int x1, int y1)
    {
        index i1 = static_cast<index>(x1);
        index j1 = static_cast<index>(y1);

        // Glauber deltaE with PBC
        return 2.0 * grid[i1][j1] * (grid[(i1 + 1) % size][j1] + grid[(i1 - 1 + size) % size][j1] + grid[i1][(j1 + 1) % size] + grid[i1][(j1 - 1 + size) % size]);
    }
    

    int get(int i, int j)
    {
        return grid[static_cast<index>(i)][static_cast<index>(j)];
    }

    void set(int i, int j, int val)
    {
        grid[static_cast<index>(i)][static_cast<index>(j)] = val;
    }

    void loadFromFile(FILE *fp)
    {
        if (!fp)
        {
            cerr << "Error: file pointer is null in loadFromFile()\n";
            return;
        }
        int value, spin;
        while (fscanf(fp, "%d %d", &value, &spin) == 2)
        {
            index row = (value - 1) / size;
            index col = (value - 1) % size;
            if (row < size && col < size)
                grid[row][col] = spin;
        }
    }
};

#endif