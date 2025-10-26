#pragma once
#include <map>
#include <cmath>
#include <cstring>
#include <iostream>
#include <algorithm>
#include <stdexcept>
#include <sys/time.h>
#define THROW(r) if ((r) < 0) throw runtime_error("evdev or udev error");
#define THROWERR(r, err) if ((r) < 0) throw runtime_error(err);
#define STREMPTY(s) if (strlen(s) == 0) throw runtime_error("evdev or udev error");
#define STREMPTYERR(s, err) if (strlen(s) == 0) throw runtime_error(err);
#define THROWNUL(r) if ((r) == nullptr) throw runtime_error("evdev or udev error");
#define THROWNULERR(r, err) if ((r) == nullptr) throw runtime_error(err);

using namespace std;

namespace utils {
    /**
     * get value at key from map
     * if key doesnt exist on map then the given default value will be returned
     */
    template<typename K, typename V> constexpr V get_or(const map<K, V> &m, const K key, const V def) {
        try {
            V val = m.at(key);
            return val;
        } catch (const out_of_range &e) {};
        return def;
    }
    inline void print_verbose(string str, bool verbose) {
        if (verbose) {
            cout << "Debug: " << str << endl;
        }
    }
    /**
     * clamp number between 2 values
     */
    template <typename N> inline N clamp(N val, N min_val, N max_val) {
        return max(min(val, max_val), min_val);
    }
    inline unsigned char abs_to_button(float val) {
        if (val > 0.75) return 255;
        return 0;
    }
    inline struct timeval now() {
        struct timeval tv;
        gettimeofday(&tv, NULL);
        return tv;
    }
    template<typename I> inline const unsigned char *i2uc(I n) {
        const size_t sz = sizeof(I);
        unsigned char *c = (unsigned char*)malloc(sz);
        union pkg {
            I i;
            unsigned char uc[sz];
        };
        union pkg p;
        p.i = n;
        memcpy(c, p.uc, sz);
        return c;
    }
    template<typename I> inline const I uc2i(const unsigned char *uc) {
        const size_t sz = sizeof(I);
        union pkg {
            I ui;
            unsigned char uc[sz];
        };
        union pkg p;
        memcpy(p.uc, uc, sz);
        return p.ui;
    }
    template<typename I, size_t N> inline const unsigned char *ii2uc(array<I, N> &arr) {
        const size_t sz = sizeof(I);
        unsigned char *c = (unsigned char*)malloc(sz * N);
        for (size_t i = 0; i < N; i++) {
            const unsigned char *cur = i2uc<I>(arr[i]);
            memcpy(c + (sz * i), cur, sz);
            free((void*)cur);
        }
        return c;
    }
    // text formatting
    namespace text {
        // ANSI
        const string END = "\x1b[0m";
        const string BOLD = "\x1b[1m";
        const string GREEN = "\x1b[32m";
        constexpr string wrap(const string s, const string pre) {
            return pre + s + END;
        }
        // other
        constexpr string center(const string s, const unsigned int _len, const char ch) {
            size_t len = _len - s.size();
            size_t left = floor(((float)len) / 2.0);
            return string(left, ch) + s + string(len - left, ch);
        }
        constexpr string lAlign(const string s, const unsigned int len) {
            return s + string(len - s.size(), ' ');
        }
        constexpr string lAlign(const unsigned int slen, const unsigned int len) {
            return string(len - slen, ' ');
        }
    };
};

class Logger {
public:
    Logger(bool _verbose): verbose(_verbose) {};
protected:
    void VPRINT(string str) {
        utils::print_verbose(str, verbose);
    }
    bool isVerbose() const {
        return verbose;
    }
private:
    bool verbose;
};