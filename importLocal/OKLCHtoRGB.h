#define _USE_MATH_DEFINES
#include <cmath>
#include <iostream>
#include <algorithm>
// Helper functions for cubic root
inline double cbrt_safe(double x)
{
     return x >= 0 ? std::cbrt(x) : -std::cbrt(-x);
}
// Clamp function
inline double clamp(double value, double min, double max)
{
     return std::max(min, std::min(max, value));
}
// Convert OKLCH to RGB
void oklchToRgb(double l, double c, double h, double &r, double &g, double &b)
{
     // Step 1: Convert OKLCH to OKLab
     double a = c * std::cos(h * M_PI / 180.0);
     double b_ = c * std::sin(h * M_PI / 180.0);
     // Step 2: Convert OKLab to linear sRGB
     double l_ = l + 0.3963377774 * a + 0.2158037573 * b_;
     double m_ = l - 0.1055613458 * a - 0.0638541728 * b_;
     double s_ = l - 0.0894841775 * a - 1.2914855480 * b_;
     double l_cubed = l_ * l_ * l_;
     double m_cubed = m_ * m_ * m_;
     double s_cubed = s_ * s_ * s_;
     r = +4.0767416621 * l_cubed - 3.3077115913 * m_cubed + 0.2309699292 * s_cubed;
     g = -1.2684380046 * l_cubed + 2.6097574011 * m_cubed - 0.3413193965 * s_cubed;
     b = -0.0041960863 * l_cubed - 0.7034186147 * m_cubed + 1.7076147010 * s_cubed;
     // Step 3: Convert linear sRGB to standard sRGB
     auto linearToSrgb = [](double channel)
     {
          return channel <= 0.0031308 ? 12.92 * channel : 1.055 * std::pow(channel, 1 / 2.4) - 0.055;
     };
     r = clamp(linearToSrgb(r), 0.0, 1.0);
     g = clamp(linearToSrgb(g), 0.0, 1.0);
     b = clamp(linearToSrgb(b), 0.0, 1.0);
}
int main()
{
     // Example: Convert OKLCH (Lightness=0.7, Chroma=0.15, Hue=200°) to RGB
     double r, g, b;
     oklchToRgb(0.7, 0.15, 200, r, g, b);
     // Output the RGB values
     std::cout << "RGB: (" << r << ", " << g << ", " << b << ")" << std::endl;
     return 0;
}