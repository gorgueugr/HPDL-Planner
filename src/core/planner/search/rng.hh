#ifndef HPDL_SEARCH_RNG_HH
#define HPDL_SEARCH_RNG_HH

/**
 * Deterministic session RNG (xorshift64*).
 *
 * The planner used the global rand() for :random compound tasks, whose state
 * cannot be saved or restored: BFS and IDS replay paths from the root and a
 * random method order would change between replays. Plan owns a PlannerRng,
 * seeded once from --seed; strategies snapshot/restore its state around
 * replays and selector policies draw from the same stream.
 */
struct PlannerRngState {
    unsigned long long state;
};

class PlannerRng {
    public:
        PlannerRng(void) : state_(0x9e3779b97f4a7c15ULL) {}

        void seed(unsigned int s) {
            state_ = ((unsigned long long) s << 32) ^ 0x9e3779b97f4a7c15ULL;
            if (state_ == 0)
                state_ = 0x9e3779b97f4a7c15ULL;
            // Warm up so nearby seeds diverge immediately.
            next();
        }

        unsigned int next(void) {
            unsigned long long x = state_;
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            state_ = x;
            return (unsigned int) ((x * 2685821657736338717ULL) >> 32);
        }

        /** Uniform integer in [0, n), or 0 when n <= 0. */
        int below(int n) {
            if (n <= 0)
                return 0;
            return (int) (next() % (unsigned int) n);
        }

        PlannerRngState state(void) const {
            PlannerRngState s;
            s.state = state_;
            return s;
        }

        void setState(const PlannerRngState & s) {
            state_ = s.state ? s.state : 0x9e3779b97f4a7c15ULL;
        }

        // URBG interface so std::shuffle can draw from the session stream.
        using result_type = unsigned int;
        static constexpr result_type min(void) { return 0; }
        static constexpr result_type max(void) { return 0xffffffffu; }
        result_type operator()(void) { return next(); }

    private:
        unsigned long long state_;
};

#endif
