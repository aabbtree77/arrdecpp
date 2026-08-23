#ifndef ARRDE_H
#define ARRDE_H

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
#endif

#include <algorithm>
#include <cmath>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <variant>

namespace minion
{

    /**
     * @brief Alias for the variant type to hold different types of configuration values.
     */
    using ConfigValue = std::variant<bool, int, double, std::string>;

    enum class TerminationStatus
    {
        Running,
        MaxEvaluationsReached,
        CallbackStopped,
        RuntimeError
    };

    /**
     * @struct MinionResult
     * @brief A structure to store the result of an optimization process.
     */
    struct MinionResult
    {
        std::vector<double> x;
        double fun;
        size_t nit;
        size_t nfev;
        TerminationStatus status;
        std::string message;

        /**
         * @brief Default constructor.
         */
        MinionResult()
            : fun(std::numeric_limits<double>::infinity()),
              nit(0),
              nfev(0),
              status(TerminationStatus::RuntimeError),
              message("") {};

        /**
         * @brief Parameterized constructor.
         * @param x_ The solution vector.
         * @param fun_ The objective function value at the solution.
         * @param nit_ The number of iterations performed.
         * @param nfev_ The number of function evaluations performed.
         * @param status_ Why the optimizer stopped.
         * @param message_ A message describing the result.
         */
        MinionResult(
            const std::vector<double> &x_,
            double fun_,
            size_t nit_,
            size_t nfev_,
            TerminationStatus status_,
            const std::string &message_)
            : x(x_), fun(fun_), nit(nit_), nfev(nfev_), status(status_), message(message_) {};

        /**
         * @brief Destructor.
         */
        ~MinionResult() {}

        /**
         * @brief Assignment operator.
         * @param other The other MinionResult object to assign from.
         * @return Reference to the assigned MinionResult object.
         */
        MinionResult &operator=(const MinionResult &other)
        {
            if (this != &other)
            {
                x = other.x;
                fun = other.fun;
                nit = other.nit;
                nfev = other.nfev;
                status = other.status;
                message = other.message;
            }
            return *this;
        }
    };

    /**
     * @class Options
     * @brief A flexible configuration class for managing key-value pairs with varying data types.
     *
     * The `Options` class allows storing, retrieving, and managing settings using key-value pairs.
     * Values can be of any type, making it suitable for dynamic configuration needs.
     */
    class Options
    {
    private:
        std::map<std::string, ConfigValue> settings;

    public:
        /**
         * @brief Parameterized constructor to initialize settings with a predefined map.
         * @param inputSettings A map of key-value pairs to initialize the configuration.
         */
        Options(std::map<std::string, ConfigValue> inputSettings) : settings(inputSettings) {};

        /**
         * @brief Destructor for the Options class.
         */
        ~Options() {};

        /**
         * @brief Retrieve a value for a given key from the settings.
         *
         * This method retrieves the value associated with the specified key.
         * If the key does not exist or the type does not match, an exception is thrown.
         *
         * @tparam T The expected type of the value.
         * @param key The key whose associated value is to be retrieved.
         * @param defaultValue default value when there is a problem when accessing the key value.
         * @return The value associated with the key, cast to the specified type.
         * @throws std::runtime_error If the key is not found or the type does not match.
         */
        template <typename T>
        T get(const std::string &key, T defaultValue) const
        {
            T ret = defaultValue;
            auto it = settings.find(key);
            if (it != settings.end())
            {
                try
                {
                    ret = std::get<T>(it->second);
                }
                catch (const std::exception &e)
                {
                    std::cerr << "Problem when accessing value of option key " + key << "\n";
                    std::cerr << e.what() << "\n";
                }
            }
            else
            {
                std::cerr << "Key not found or type mismatch: " + key << ". Default value will be returned.\n";
            }
            return ret;
        }
    };

    /**
     * @typedef MinionFunction
     * @brief A function type that takes a vector of vectors of doubles and a void pointer and returns a vector of doubles.
     */
    typedef std::function<std::vector<double>(const std::vector<std::vector<double>>&, void*)> MinionFunction;

    /**
     * @brief Set the global seed for the random number generator.
     * @param seed The seed to set.
     */
    void set_global_seed(unsigned int seed);

    /**
     * @brief Get the global random number generator.
     * @return A reference to the global random number generator.
     */
    std::mt19937& get_rng();

    /**
     * @brief Select a random subset of elements from a vector.
     * @tparam T The type of the elements in the vector.
     * @param v The input vector.
     * @param n The number of elements to select.
     * @param replace If true, selection is done with replacement.
     * @return A vector containing n randomly selected elements from the input vector.
     */
    template <typename T>
    std::vector<T> random_choice(const std::vector<T>& v, size_t n, bool replace = false) {
        std::vector<T> result;
        std::mt19937& rng = get_rng();

        if (replace) {
            std::uniform_int_distribution<size_t> dist(0, v.size() - 1);
            for (size_t i = 0; i < n; ++i) {
                result.push_back(v[dist(rng)]);
            }
        } else {
            std::vector<T> copy = v;
            std::shuffle(copy.begin(), copy.end(), rng);
            result.insert(result.end(), copy.begin(), copy.begin() + n);
        }

        return result;
    }


    /**
     * @brief Template function to find the minimum value in a vector.
     *
     * This function takes a vector of any numeric type and returns the minimum value
     * in the vector. If the vector is empty, it throws a std::runtime_error.
     *
     * @tparam T The type of the elements in the vector.
     * @param vec The vector containing the elements.
     * @return The minimum value in the vector.
     * @throws std::runtime_error If the vector is empty.
     */
    template <typename T>
    T findMin(const std::vector<T>& vec) {
        // Check if the vector is empty
        if (vec.empty()) {
            throw std::runtime_error("The vector is empty");
        }

        // Use std::min_element to find the minimum element
        auto minIt = std::min_element(vec.begin(), vec.end());

        // Dereference the iterator to get the value
        return *minIt;
    }

    /**
     * @brief Template function to find the index of the minimum value in a vector.
     *
     * This function takes a vector of any type and returns the index of the minimum value
     * in the vector. If the vector is empty, it throws a std::runtime_error.
     *
     * @tparam T The type of the elements in the vector.
     * @param vec The vector containing the elements.
     * @return The index of the minimum value in the vector.
     * @throws std::runtime_error If the vector is empty.
     */
    template <typename T>
    std::size_t findArgMin(const std::vector<T>& vec) {
        // Check if the vector is empty
        if (vec.empty()) {
            throw std::runtime_error("The vector is empty");
        }

        // Use std::min_element to find the minimum element
        auto minIt = std::min_element(vec.begin(), vec.end());

        // Get the index of the minimum element
        return std::distance(vec.begin(), minIt);
    }

    /**
     * @brief Template function to find the index of the maximum value in a vector.
     *
     * This function takes a vector of any type and returns the index of the maximum value
     * in the vector. If the vector is empty, it throws a std::runtime_error.
     *
     * @tparam T The type of the elements in the vector.
     * @param vec The vector containing the elements.
     * @return The index of the maximum value in the vector.
     * @throws std::runtime_error If the vector is empty.
     */
    template <typename T>
    std::size_t findArgMax(const std::vector<T>& vec) {
        // Check if the vector is empty
        if (vec.empty()) {
            throw std::runtime_error("The vector is empty");
        }

        // Use std::max_element to find the maximum element
        auto maxIt = std::max_element(vec.begin(), vec.end());

        // Get the index of the maximum element
        return std::distance(vec.begin(), maxIt);
    }

    /**
     * @brief Create a vector of length N with elements selected randomly from 0 to Ninput - 1.
     * @param Ninput The length of the initial vector (0 to Ninput - 1).
     * @param N The number of elements to select.
     * @param replace If true, selection is done with replacement.
     * @return A vector of length N with randomly selected elements from 0 to Ninput - 1.
     */
    std::vector<size_t> random_choice(size_t Ninput, size_t N, bool replace = false);

    /**
     * @brief Generate a random double in the range [low, high).
     * @param low The lower bound of the range.
     * @param high The upper bound of the range.
     * @return A random double in the specified range.
     */
    double rand_gen(double low=0.0, double high=1.0);

    /**
     * @brief Generate a random integer in the range [0, n-1].
     * @param n The upper bound of the range.
     * @return A random integer in the specified range.
     */
    size_t rand_int(size_t n);

    /**
     * @brief Sample from a normal distribution.
     *
     * Generates a random number from a normal distribution with specified mean
     * and standard deviation using the global random number generator.
     *
     * @param mu Mean of the normal distribution.
     * @param s Variance (or standard deviation) of the normal distribution.
     * @return Random sample from the normal distribution.
     */
    double rand_norm(double mu, double s);

    /**
     * @brief Generate a random number from a Cauchy distribution.
     *
     * This function generates a random number using a Cauchy distribution with a
     * specified location (median) and scale (half-width at half-maximum).
     *
     * @param location The location parameter of the Cauchy distribution.
     * @param scale The scale parameter of the Cauchy distribution.
     * @return A random number from the Cauchy distribution.
     */
    double rand_cauchy(double location, double scale);

    /**
     * @brief Get the indices that would sort a vector.
     * @param v The input vector.
     * @param ascending Whether to sort in ascending order (default is true).
     * @return A vector of indices that would sort the input vector.
     */
    std::vector<size_t> argsort(const std::vector<double>& v, bool ascending = true);

    /**
     * @brief Clamp a value between a low and high range.
     * @tparam T The type of the value.
     * @param value The value to clamp.
     * @param low The lower bound.
     * @param high The upper bound.
     * @return The clamped value.
     */
    template <typename T>
    T clamp(T value, T low, T high) {
        if (value < low) {
            return low;
        } else if (value > high) {
            return high;
        } else {
            return value;
        }
    }

    /**
     * @brief Perform Latin Hypercube Sampling.
     * @param bounds The bounds for each dimension.
     * @param population_size The number of samples to generate.
     * @return A vector of vectors containing the samples.
     */
    std::vector<std::vector<double>> latin_hypercube_sampling(const std::vector<std::pair<double, double>>& bounds, size_t population_size);

    /**
     * @brief Perform random Sampling.
     * @param bounds The bounds for each dimension.
     * @param population_size The number of samples to generate.
     * @return A vector of vectors containing the samples.
     */
    std::vector<std::vector<double>> random_sampling(const std::vector<std::pair<double, double>>& bounds, size_t population_size);

    /**
     * @brief Calculate the mean and standard deviation of a vector.
     * @param arr The input vector.
     * @param weight The weights for each element.
     * @return A tuple containing the mean and standard deviation.
     */
    std::tuple<double, double> getMeanStd(const std::vector<double>& arr, const std::vector<double>& weight);

    /**
     * @brief Calculate the mean of a vector.
     * @param vec The input vector.
     * @return The mean of the vector.
     */
    double calcMean(const std::vector<double>& vec);

    /**
     * @brief Calculate the standard deviation of a vector.
     * @param vec The input vector.
     * @return The standard deviation of the vector.
     */
    double calcStdDev(const std::vector<double>& vec);

    /**
     * @brief Enforce bounds on a set of candidate solutions.
     * @param new_candidates The candidate solutions to enforce bounds on.
     * @param bounds The bounds for each dimension.
     * @param strategy The strategy for enforcing the bounds.
     */
    void enforce_bounds(std::vector<std::vector<double>>& new_candidates, const std::vector<std::pair<double, double>>& bounds, const std::string& strategy);

/**
 * @class ARRDE
 * @brief Class implementing the Adaptive Restart-Refine Differential Evolution algorithm.
 */
class ARRDE {
    public:
        // Optimizer problem/budget/callback state (relocated from MinimizerBase).
        MinionFunction func;
        std::vector<std::pair<double, double>> bounds;
        std::vector<std::vector<double>> x0;
        size_t maxevals;
        MinionResult minionResult;
        MinionResult best_so_far;
        std::string boundStrategy;
        int seed;
        std::function<bool(MinionResult*)> callback;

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
        // Optimizer plumbing (relocated from MinimizerBase).
        std::map<std::string, ConfigValue> optionMap;
        bool hasInitialized = false;
        void *data = nullptr;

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

        // Best-so-far lifecycle and callback stop handling (relocated from MinimizerBase).
        void resetBestSoFar();
        void updateBestSoFar(const MinionResult &result);
        MinionResult finalizeBestSoFar(
            TerminationStatus status,
            const std::string &message,
            size_t nfev,
            size_t nit = 0);
        bool shouldStopFromCallback(MinionResult &result);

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
            func(func), bounds(bounds), x0(x0), data(data), callback(callback), maxevals(maxevals), seed(seed)
        {
            if (!bounds.empty() && bounds[0].first >= bounds[0].second)
            {
                throw std::invalid_argument("Invalid bounds.");
            }
            if (!x0.empty())
            {
                for (auto &x : x0)
                {
                    if (x.size() != bounds.size())
                        throw std::invalid_argument("Initial guesses must have the same dimension as the length of the bounds.");
                };
            }
            if (seed != -1)
                set_global_seed(seed);
            optionMap = options;
        };

        /**
         * @brief Adapts parameters of the algorithm.
         */
        void adaptParameters();

        /**
         * @brief Initialize the algorithm given the input settings.
         */
        void initialize  ();

        /**
         * @brief Optimizes the objective function.
         * @return The result of the optimization.
         */
        MinionResult optimize();

    protected:
        /**
         * @brief Hook that runs whenever the global best is updated.
         * @param candidate The new global best candidate.
         * @param fitnessValue The fitness of the candidate.
         * @param improved True if the candidate improves the previous best.
         */
        void onBestUpdated(const std::vector<double>& candidate, double fitnessValue, bool improved);

    private:
        bool has_best_so_far = false;
};

}

#endif
