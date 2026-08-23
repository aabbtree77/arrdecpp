#ifndef ARRDE_H
#define ARRDE_H

#include <algorithm>
#include <cmath>
#include <iostream>

#include "minimizer_base.h"
#include "default_options.h"
#include "utility.h"

namespace minion {

/**
 * @class ARRDE
 * @brief Class implementing the Adaptive Restart-Refine Differential Evolution algorithm.
 */
class ARRDE : public MinimizerBase {
    public:
        // Differential evolution engine state (relocated from Differential_Evolution).
        std::vector<std::vector<double>> population;
        std::vector<double> fitness;
        std::vector<double> best;
        double best_fitness;
        std::vector<std::vector<double>> archive;
        std::vector<double> archive_fitness;
        size_t populationSize;
        size_t Nevals=0;

        //these objects must be updated in init and adapt parameters.
        std::vector<double> F, CR;
        std::vector<size_t> p;
        std::string mutation_strategy;
        bool useLatin = false;

        std::vector<double> M_CR, M_F;
        size_t memorySize=50;
        std::vector<std::vector<double>> population_records, archive_records;
        std::vector<double> fitness_records, archive_fitness_records;
        std::vector<double> MCR_records, MF_records;
        std::vector<std::vector<double>> first_run_archive;
        std::vector<double> first_run_archive_fitness;
        static constexpr size_t archiveRecordMaxSize = 1000;
        size_t first_run_archive_max_size = 0;

    private :
        // Differential evolution internals (relocated from Differential_Evolution).
        std::vector<double> trial_fitness;
        std::vector<double> fitness_before;
        std::vector<size_t> sorted_indices;

        /**
         * @brief Mutates a given individual.
         * @param idx Index of the individual to mutate.
         * @return A mutated individual.
         */
        std::vector<double> mutate(size_t idx);

        /**
         * @brief Performs binomial crossover.
         * @param target The target vector.
         * @param mutant The mutant vector.
         * @param CR The crossover rate.
         * @return The result of the crossover.
         */
        std::vector<double> _crossover_bin(const std::vector<double>& target, const std::vector<double>& mutant, double CR);

        /**
         * @brief Performs crossover.
         * @param target The target vector.
         * @param mutant The mutant vector.
         * @param CR The crossover rate.
         * @return The result of the crossover.
         */
        std::vector<double> crossover(const std::vector<double>& target, const std::vector<double>& mutant, double CR);

        /**
         * @brief Initializes the population and other parameters.
         */
        void init ();

        /**
         * @brief Performs a differential evolution operation to generate trial solutions.
         * @param trials The generated trial solutions.
         */
        void doDE_operation(std::vector<std::vector<double>>& trials);

        double archive_size_ratio;
        size_t memoryIndex=0;
        bool do_refine=false;
        double spread;

        bool refine = false;
        bool restart = false;
        bool first_run = true;
        double bestOverall =  std::numeric_limits<double>::max();
        double decrease=0.9;
        double reltol;
        double restartRelTol;
        double refineRelTol;
        size_t Nrestart=1; //nitially set to 1, first run is consedered a restart
        std::vector<std::vector<std::pair<double, double>>> locals;
        double maxRestart =2;

        size_t newPopulationSize = 0;
    private :

        /**
         * @brief Checks if a value is between two bounds.
         * @param x The value to check.
         * @param low The lower bound.
         * @param high The upper bound.
         * @return True if x is between low and high, false otherwise.
         */
        bool checkIsBetween(double x, double low, double high);

        /**
         * @brief Checks if a value is outside of all given local intervals.
         * @param x The value to check.
         * @param local The list of local intervals.
         * @return True if x is outside all intervals, false otherwise.
         */
        bool checkOutsideLocals(double x, const std::vector<std::pair<double, double>>& local);

        /**
         * @brief Merges overlapping intervals.
         * @param intervals The list of intervals to merge.
         * @return A list of merged intervals.
         */
        std::vector<std::pair<double, double>> merge_intervals(const std::vector<std::pair<double, double>>& intervals);

        /**
         * @brief Merges overlapping intervals for multiple variables.
         * @param intervals The list of interval lists to merge.
         * @return A list of merged interval lists.
         */
        std::vector<std::vector<std::pair<double, double>>> merge_intervals(std::vector<std::vector<std::pair<double, double>>>& intervals);

        /**
         * @brief Samples a value outside of the given local bounds.
         * @param low The lower bound of the entire range.
         * @param high The upper bound of the entire range.
         * @param local_bounds The local bounds to avoid.
         * @return A sampled value outside of the local bounds.
         */
        double sample_outside_local_bounds(double low, double high, const std::vector<std::pair<double, double>>& local_bounds);

        /**
         * @brief Applies local constraints to a given solution.
         * @param p The solution to constrain.
         * @return The constrained solution.
         */
        std::vector<double> applyLocalConstraints(const std::vector<double>& p);

        /**
         * @brief Updates the local constraints based on the current population.
         */
        void update_locals();

        void adjustPopulationSize();
        void adjustArchiveSize();
        void processRestartCycle();
        void executeRestart(size_t targetSize);
        void executeRefine(size_t targetSize);
        void updateParameterMemory();
        void resampleControlParameters();
        void addToFirstRunArchive(const std::vector<double>& candidate, double fitnessValue);


    public :

         /**
         * @brief Constructor
         *
         * @param func The objective function to minimize.
         * @param bounds The bounds for the variables.
         * @param x0 The initial guesses for the solution. Note that Minion assumes multiple initial guesses, thus, x0 is an std::vector<std::vector<double>> object. These guesses will be used for population initialization.
         * @param data Additional data for the objective function.
         * @param callback Callback invoked with intermediate results. Return true to stop optimization; return false to continue.
         * @param maxevals The maximum number of evaluations.
         * @param seed The seed for random number generation.
         * @param options Option map that specifies further configurational settings for the algorithm.
         */
        ARRDE(
            MinionFunction func,
            const std::vector<std::pair<double, double>>& bounds,
            const std::vector<std::vector<double>>& x0 = {},
            void* data = nullptr,
            std::function<bool(MinionResult*)> callback = nullptr,
            size_t maxevals = 100000,
            int seed=-1,
            std::map<std::string, ConfigValue> options = std::map<std::string, ConfigValue>()
        ) :
            MinimizerBase(func, bounds, x0, data, callback, maxevals, seed, options){};

        /**
         * @brief Adapts parameters of the algorithm.
         */
        void adaptParameters();

        /**
         * @brief Initialize the algorithm given the input settings.
         */
        void initialize  () override;

        /**
         * @brief Optimizes the objective function.
         * @return The result of the optimization.
         */
        MinionResult optimize() override;

    protected:
        /**
         * @brief Hook that runs whenever the global best is updated.
         * @param candidate The new global best candidate.
         * @param fitnessValue The fitness of the candidate.
         * @param improved True if the candidate improves the previous best.
         */
        void onBestUpdated(const std::vector<double>& candidate, double fitnessValue, bool improved);
};

}
#endif
