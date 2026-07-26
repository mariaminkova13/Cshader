// C++ program to generate Gaussian filter
#define _USE_MATH_DEFINES // needed for M_PI on MSVC; harmless elsewhere
#include <cmath>
#include <iomanip>
#include <iostream>
using namespace std;

const int radius = 2;
const int width = 1 + (2*radius);

// Function to create Gaussian filter
void FilterCreation(double GKernel[][width])
{
     // initialising standard deviation to 1.0
     double sigma = 1.0;
     double r, s = 2.0 * sigma * sigma;

     // sum is for normalization
     double sum = 0.0;

     // generating kernel
     for (int x = -radius; x <= radius; x++)
     {
          for (int y = -radius; y <= radius; y++)
          {
               r = sqrt(x * x + y * y);
               GKernel[x + radius][y + radius] = (exp(-(r * r) / s)) / (M_PI * s);
               sum += GKernel[x + radius][y + radius];
          }
     }

     // normalising the Kernel
     for (int i = 0; i < width; ++i)
          for (int j = 0; j < width; ++j)
               GKernel[i][j] /= sum;
}

// Driver program to test above function
int main()
{
     double GKernel[width][width];
     FilterCreation(GKernel);

     for (int i = 0; i < width; ++i)
     {
          for (int j = 0; j < width; ++j)
               cout << GKernel[i][j] << "\t";
          cout << endl;
     }
}