#ifndef R1279_HPP
#define R1279_HPP

#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

/**
 * @brief Multiplicative Lagged Fibonacci Generator (LFG).
 * REPRODUCIBILITY MODE: Identical output to r1279.f90 + ran2.f
 */
class R1279
{
public:
    // --- Standard Library Interface ---
    using result_type = uint32_t;
    static constexpr result_type min() { return 0; }
    static constexpr result_type max() { return 2147483647; } // 2^31 - 1

    inline result_type operator()()
    {
        ioffset = (ioffset + 1) & 2047;

        // Exact replication of Fortran logic:
        // irand(ioffset) = irand(index1) * irand(index2)
        // Note: We rely on standard 2's complement signed overflow here,
        // which matches the Fortran behavior on x86/x64 systems.
        irand[ioffset] = irand[index1[ioffset]] * irand[index2[ioffset]];

        // Fortran ishft(..., -1) is a LOGICAL shift.
        // We cast to uint32_t to ensure logical shifting (zero-fill).
        return static_cast<uint32_t>(irand[ioffset]) >> 1;
    }

    // --- Constructor ---
    R1279(int32_t seed) : irand(BUFFER_SIZE), index1(BUFFER_SIZE), index2(BUFFER_SIZE)
    {
        // 1. Setup indices (same as Fortran setr1279)
        ioffset = 0;
        for (int ispoke = 0; ispoke < BUFFER_SIZE; ++ispoke)
        {
            index1[ispoke] = (ispoke - 1279) & 2047;
            index2[ispoke] = (ispoke - 418) & 2047;
        }

        // 2. Initialize buffer using legacy Ran2 to match Fortran exactly
        // Reference: setr1279 subroutine in r1279.f90
        Ran2 legacy_rng(seed); // Handles the "localseed = -abs(iseed)" logic internally

        for (int ispoke = 0; ispoke < BUFFER_SIZE; ++ispoke)
        {
            irand[ispoke] = 0;
            // Reconstruct the bit-generation loop
            for (int ibit = 0; ibit < 31; ++ibit)
            {
                int one_bit = 0;
                if (legacy_rng.next() > 0.5)
                    one_bit = 1;

                // Fortran: irand = ior(irand, ishft(one_bit, ibit))
                irand[ispoke] |= (one_bit << ibit);
            }
            // Fortran: irand = 2 * irand + 1
            irand[ispoke] = (irand[ispoke] << 1) | 1;
        }
    }

private:
    static const int BUFFER_SIZE = 2048;
    std::vector<int32_t> irand;
    std::vector<int> index1;
    std::vector<int> index2;
    int ioffset;

    // --- Helper Class: Ran2 Port ---
    // Encapsulates the state of the Numerical Recipes ran2 generator
    // so we don't need global variables like the Fortran version.
    class Ran2
    {
    private:
        static const int IM1 = 2147483563;
        static const int IM2 = 2147483399;
        static const int IA1 = 40014;
        static const int IA2 = 40692;
        static const int IQ1 = 53668;
        static const int IQ2 = 52774;
        static const int IR1 = 12211;
        static const int IR2 = 3791;
        static const int NTAB = 32;
        static const int IMM1 = IM1 - 1;
        const int NDIV = 1 + IMM1 / NTAB;
        const double AM = 1.0 / IM1;
        const double EPS = 1.2e-7;
        const double RNMX = 1.0 - EPS;

        int32_t idum;  // Main seed state
        int32_t idum2; // Secondary state
        int32_t iy;
        std::vector<int32_t> iv;

    public:
        Ran2(int32_t seed) : iv(NTAB)
        {
            idum = seed; // In Fortran this was passed as argument
            // Logic from ran2.f: initialization if idum <= 0 [cite: 17]
            // setr1279 calls it with -abs(seed), ensuring initialization runs.
            if (idum >= 0)
                idum = -idum; // Force initialization logic

            idum2 = 123456789;
            iy = 0;

            // Initialization phase (lines 14-23 in ran2.f)
            idum = (idum == 0) ? 1 : -idum; // max(-idum, 1)
            idum2 = idum;

            for (int j = NTAB + 7; j >= 0; --j)
            {
                int k = idum / IQ1;
                idum = IA1 * (idum - k * IQ1) - k * IR1;
                if (idum < 0)
                    idum += IM1;
                if (j < NTAB)
                    iv[j] = idum;
            }
            iy = iv[0];
        }

        double next()
        {
            int k = idum / IQ1;
            idum = IA1 * (idum - k * IQ1) - k * IR1;
            if (idum < 0)
                idum += IM1;

            k = idum2 / IQ2;
            idum2 = IA2 * (idum2 - k * IQ2) - k * IR2;
            if (idum2 < 0)
                idum2 += IM2;

            int j = iy / NDIV;
            iy = iv[j] - idum2;
            iv[j] = idum;
            if (iy < 1)
                iy += IMM1;

            double temp = AM * iy;
            if (temp > RNMX)
                return RNMX;
            return temp;
        }
    };
};

#endif