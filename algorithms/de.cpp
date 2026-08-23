#include "de.h"

namespace minion {

std::vector<double> Differential_Evolution::mutate(size_t idx){
    size_t r1, r2;
    double Find = F[idx];
    size_t pind = p[idx];
    std::vector<double> mutant;
    auto select_pbest_index = [&](size_t top_limit) {
        if (sorted_indices.empty()) {
            throw std::runtime_error("Sorted indices not available for p-best selection.");
        }
        size_t top_count = top_limit == 0 ? 1 : std::min(top_limit, sorted_indices.size());
        std::vector<size_t> top(sorted_indices.begin(), sorted_indices.begin() + top_count);
        return random_choice(top, 1).front();
    };

    auto pbestind = select_pbest_index(pind);
    do {
        r1 = rand_int(population.size());
    } while (r1 == idx);
    do {
        r2 = rand_int(population.size() + archive.size());
    } while (r2 == idx || r2 == r1);
    mutant = population[idx];
    for (size_t i = 0; i < population[idx].size(); ++i) {
        if (r2 < population.size()) {
            // r2 is from population
            mutant[i] += Find * (population[pbestind][i] - population[idx][i]) + Find * (population[r1][i] - population[r2][i]);
        } else {
            // r2 is from archive
            mutant[i] += Find * (population[pbestind][i] - population[idx][i]) + Find * (population[r1][i] - archive[r2 - population.size()][i]);
        }
    }
    return mutant;
};

std::vector<double> Differential_Evolution::_crossover_bin(const std::vector<double>& target, const std::vector<double>& mutant, double C) {
    std::vector<double> trial = target; 
    size_t randInd = rand_int(target.size());
    for (size_t i = 0; i < target.size(); ++i) {
        if (rand_gen()<C || i==randInd) {
            trial[i] = mutant[i];
        };
    }
    return trial;
};

std::vector<double> Differential_Evolution::crossover(const std::vector<double>& target, const std::vector<double>& mutant, double C) {
    return _crossover_bin(target, mutant, C);
}


void Differential_Evolution::init (){
    if (useLatin) population = latin_hypercube_sampling(bounds, populationSize);
    else population = random_sampling(bounds, populationSize);
    if (!x0.empty()) {
        for (int i=0; i<x0.size(); i++) {
            if ( i < population.size() ) population[i] = x0[i];
        };
    };
    fitness = func(population, data);
    size_t best_idx = findArgMin(fitness);
    best = population[best_idx];
    best_fitness = fitness[best_idx];
    Nevals += population.size();
    minionResult = MinionResult(best, best_fitness, 0, Nevals, TerminationStatus::Running, "");
    updateBestSoFar(minionResult);
};

void Differential_Evolution::doDE_operation(std::vector<std::vector<double>>& trials){
    size_t popsize = population.size();
    std::vector<double> mutant;
    if (!fitness.empty()) {
        sorted_indices = argsort(fitness, true);
    } else {
        sorted_indices.clear();
    }
    for (int i = 0; i < popsize; ++i) {
        mutant = mutate(i);
        trials[i] = crossover(population[i], mutant, CR[i]);
    }
};

MinionResult Differential_Evolution::optimize() {
    if (!hasInitialized) initialize();
    try {
        archive.clear();
        archive_fitness.clear();
        resetBestSoFar();
        init();
        if (reachedMaxIterations(0)) {
            return finalizeBestSoFar(
                TerminationStatus::MaxIterationsReached,
                "Maximum number of iterations reached.",
                Nevals,
                0);
        }
        size_t iter=1;
        TerminationStatus finalStatus = TerminationStatus::MaxEvaluationsReached;
        std::string finalMessage = "Maximum number of function evaluations reached.";
        do {
            adaptParameters();
            std::vector<std::vector<double>> trials(population.size(), std::vector<double>(population[0].size()));
            doDE_operation(trials);
            enforce_bounds(trials, bounds, boundStrategy);
            trial_fitness = func(trials, data);
            Nevals += trials.size();

            std::replace_if(trial_fitness.begin(), trial_fitness.end(), [](double f) { return std::isnan(f); }, 1e+100);
            fitness_before = fitness; 
            postEvaluation(trials, trial_fitness);
            for (int i = 0; i < population.size(); ++i) {
                if (trial_fitness[i] <= fitness[i]) { 
                    if (trial_fitness[i] < fitness[i]) {
                        archive.push_back(population[i]);
                        archive_fitness.push_back(fitness_before[i]);
                    }
                    population[i] = trials[i];
                    fitness[i] = trial_fitness[i];
                };   
            }

            size_t best_idx = findArgMin(fitness);
            const double previous_best = best_fitness;
            const bool improved = fitness[best_idx] < previous_best;
            best = population[best_idx];
            best_fitness = fitness[best_idx];
            onBestUpdated(best, best_fitness, improved);
            if (best_so_far.status == TerminationStatus::CallbackStopped) {
                break;
            }
            minionResult = MinionResult(best, best_fitness, iter, Nevals, TerminationStatus::Running, "");
            updateBestSoFar(minionResult);
            const size_t completedIter = iter;
            iter++;
            if (shouldStopFromCallback(minionResult)) break;
            if (reachedMaxIterations(completedIter)) {
                finalStatus = TerminationStatus::MaxIterationsReached;
                finalMessage = "Maximum number of iterations reached.";
                break;
            }
        } while(Nevals < maxevals);

        return finalizeBestSoFar(finalStatus, finalMessage, Nevals, iter - 1);

    } catch (const std::exception& e) {
        throw std::runtime_error(e.what());
    };
}

}
