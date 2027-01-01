#include "../src/cat_controller.h"
#include <cstdio>
#include <cstdlib>

// From the repository root in an MSVC developer shell:
// cl /std:c++20 /O2 /EHsc /fp:fast /Fobuild/sweep.obj /Febuild/sweep.exe tests/follow_sweep.cpp
// build/sweep.exe 0 1 60 > build/results.csv
// Standalone sweep: 0 degrees is up, positive clockwise. Sample the rendered
// pointer tip and shaft separately from the cat position, in screen coordinates.
int main(int argc, char** argv) {
    int first = argc > 1 ? std::atoi(argv[1]) : 0;
    int stride = argc > 2 ? std::atoi(argv[2]) : 1;
    int hz = argc > 3 ? std::atoi(argv[3]) : 60;
    if (stride < 1 || first < 0 || first >= 16 || (hz != 30 && hz != 60 && hz != 120)) return 2;
    cat::CatRig rig;
    cat::Canvas2D surface;
    surface.resize(160, 160);
    std::puts("degrees,speed,followPct,distancePct,initial,tipHits,shaftHits,lastHitMs,settledHit,maxStep,finalX,finalY,maxRise,maxFall,maxVectorDelta");
    for (int dir = first; dir < 16; dir += stride) {
        double angle = dir * cat::TAU / 16;
        for (int speed : {150, 300, 600, 1200, 2000})
        for (int follow : {50, 100, 200, 300, cat::kFollowSpeedClassic})
        for (int distance : {50, 100, 150, 200, 250, 300}) {
            double vx = speed * std::sin(angle), vy = -speed * std::cos(angle);
            cat::CatController tc(2400 - vx, 2400 - vy, 0.78, false, distance);
            tc.setBounds(4800, 4800);
            tc.setFollowSpeed(follow);
            tc.setFunAnimations(true);
            int tip = 0, shaft = 0, last = -1, initial = 0, settled = 0;
            double x = 0, y = 0, step = 0;
            double dx = 0, dy = 0, rise = 0, fall = 0, change = 0;
            for (int i = -hz; i <= 8 * hz; ++i) {
                double t = i / double(hz);
                double now = 2000 + 1000 * t;
                if (i <= 0) tc.pointerMove(2400 + vx * t, 2400 + vy * t, now);
                const auto& f = tc.update(1.0 / hz, now);
                // Include the first stopped frame, using the last moving frame as reference.
                double nx = f.x - x, ny = f.y - y;
                if (i > 0) {
                    double d = std::hypot(nx, ny), prev = std::hypot(dx, dy);
                    step = std::max(step, d);
                    rise = std::max(rise, d - prev);
                    fall = std::max(fall, prev - d);
                    change = std::max(change, std::hypot(nx - dx, ny - dy));
                }
                x = f.x; y = f.y; dx = nx; dy = ny;
                if (i < 0) continue;
                if (i % (hz / 10) || (t > 3 && i % hz)) continue;
                if (std::abs(x - 2400) > 110 || std::abs(y - 2400) > 110) continue;
                surface.clear();
                cat::CatRig::DrawOpts opts;
                opts.x = 80 + x - 2400;
                opts.y = 80 + y - 2400;
                opts.scale = f.scale;
                rig.draw(surface, f.pose, opts);
                bool a = surface.pixels()[80 * 160 + 80] >> 24;
                bool b = surface.pixels()[89 * 160 + 84] >> 24;
                if (!i) initial = a || b;
                else { tip += a; shaft += b; }
                if (a || b) last = int(std::lround(t * 1000));
                if (i == 8 * hz) settled = a || b;
            }
            std::printf("%.1f,%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                dir * 22.5, speed, follow, distance, initial, tip, shaft, last, settled, step, x-2400, y-2400, rise, fall, change);
        }
        std::fflush(stdout);
    }
}
