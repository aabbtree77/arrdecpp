#include "algorithms/arrde.h" // real Minion ARRDE
#include "cec/cec2017.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <chrono>
#include <vector>
#include <string>

#include <limits> // for infinity

int main(int argc, char **argv)
{
    int func_num = 24;
    size_t D = 30;
    size_t max_evals = 300000;
    int seed = 42;

    if (argc > 1)
        func_num = std::stoi(argv[1]);
    if (argc > 2)
        D = std::stoull(argv[2]);
    if (argc > 3)
        max_evals = std::stoull(argv[3]);
    if (argc > 4)
        seed = std::stoi(argv[4]);

    // CEC-2017 object (already working with your data path)
    minion::CEC2017Functions cec(func_num, static_cast<int>(D));

    // Minion-style batch objective
    auto batch_obj = [](const std::vector<std::vector<double>> &X, void *data)
    {
        auto *c = static_cast<minion::CEC2017Functions *>(data);
        return (*c)(X);
    };

    std::vector<std::pair<double, double>> bounds(D, {-100.0, 100.0});

    /*
        // Real ARRDE
        minion::ARRDE opt(
            batch_obj,
            bounds,
            {},      // x0
            &cec,    // data pointer
            nullptr, // callback
            max_evals,
            seed);
    */

    // ---------- progress every `report_every` evaluations ----------
    size_t report_every = 10000;
    if (argc > 5)
        report_every = std::stoull(argv[5]);

    size_t next_report = report_every;
    double best_ever = std::numeric_limits<double>::infinity();

    auto progress_cb = [&](minion::MinionResult *r) -> bool
    {
        // keep the true global best seen so far
        if (r->fun < best_ever)
            best_ever = r->fun;

        if (r->nfev >= next_report || r->nfev >= max_evals)
        {
            std::cout << std::setw(12) << r->nfev
                      << "   best = " << std::scientific << std::setprecision(6)
                      << best_ever << std::endl;

            // align to the next multiple of report_every
            next_report = ((r->nfev / report_every) + 1) * report_every;
        }
        return false; // continue
    };

    // Real ARRDE – pass the callback
    minion::ARRDE opt(
        batch_obj,
        bounds,
        {},          // x0
        &cec,        // data
        progress_cb, // ← here
        max_evals,
        seed);

    auto t0 = std::chrono::steady_clock::now();
    minion::MinionResult res = opt.optimize();

    std::cout << std::setw(12) << res.nfev
              << "   best = " << std::scientific << std::setprecision(6)
              << res.fun << "   (final)" << std::endl;

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();

    std::cout << "final f = " << res.fun
              << "   nfev = " << res.nfev
              << "   time = " << sec << " s\n";

    // optional: write result file (same style as before)
    std::ofstream out("arrde_real_F" + std::to_string(func_num) + ".txt");
    out << "final_fopt " << res.fun << "\n";
    out << "error " << (res.fun - 100.0 * func_num) << "\n";
    out << "nfev " << res.nfev << "\n";
    out << "xopt";
    for (double v : res.x)
        out << " " << v;
    out << "\n";
    return 0;
}