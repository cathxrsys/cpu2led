#include <iostream>
#include <fstream>
#include <unistd.h>
#include <signal.h>
#include <algorithm>
#include <chrono>
#include <thread>
#include <filesystem>
#include <string_view>
#include <atomic>

namespace fs = std::filesystem;

#ifndef CPU2LED_VERSION
#define CPU2LED_VERSION "dev"
#endif

// Substring matched against directory names under /sys/class/leds/ to pick
// which LED to drive. List available LEDs with: ls /sys/class/leds/
// Common values: "numlock", "capslock", "scrolllock", or any full LED name
// (e.g. "input3::numlock", "platform::mute").
constexpr std::string_view LED_NAME = "numlock";

constexpr int MIN_LOAD = 5;
constexpr int MAX_LOAD = 100;
constexpr double MIN_FREQ = 0.1;
constexpr double MAX_FREQ = 14.0;
constexpr double CHECK_INTERVAL = 0.2;

std::atomic<bool> running(true);
std::atomic<double> current_freq(0.0);

std::string find_led() {
    for (const auto& entry : fs::directory_iterator("/sys/class/leds/")) {
        auto path = entry.path();
        auto filename = path.filename().string();

        if (filename.find(LED_NAME) != std::string::npos) {
            auto brightness_path = path / "brightness";
            if (fs::exists(brightness_path)) {
                return brightness_path.string();
            }
        }
    }
    return "";
}

void print_available_leds() {
    std::cerr << "Available LEDs in /sys/class/leds/:\n";
    for (const auto& entry : fs::directory_iterator("/sys/class/leds/")) {
        std::cerr << "  " << entry.path().filename().string() << "\n";
    }
    std::cerr << "Set LED_NAME in main.cpp to match one of the above and rebuild.\n";
}

class CPUMeasure {
    long long last_total = 0;
    long long last_idle = 0;
    bool first = true;
    
    std::pair<long long, long long> read_stats() {
        std::ifstream stat("/proc/stat");
        if (!stat.is_open()) return {0, 0};
        
        std::string line;
        std::getline(stat, line);
        
        long long user, nice, system, idle, iowait, irq, softirq;
        std::sscanf(line.c_str(), "cpu  %lld %lld %lld %lld %lld %lld %lld",
                     &user, &nice, &system, &idle, &iowait, &irq, &softirq);
        
        long long total = user + nice + system + idle + iowait + irq + softirq;
        long long idle_all = idle + iowait;
        
        return {total, idle_all};
    }
    
public:
    int get_usage() {
        auto [total1, idle1] = read_stats();
        
        if (first) {
            last_total = total1;
            last_idle = idle1;
            first = false;
            std::this_thread::sleep_for(std::chrono::milliseconds(int(CHECK_INTERVAL * 1000)));
            return 0;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(int(CHECK_INTERVAL * 1000)));
        
        auto [total2, idle2] = read_stats();
        
        long long total_delta = total2 - last_total;
        long long idle_delta = idle2 - last_idle;
        
        last_total = total2;
        last_idle = idle2;
        
        if (total_delta > 0) {
            int usage = static_cast<int>(100 * (total_delta - idle_delta) / total_delta);
            return std::clamp(usage, 0, 100);
        }
        return 0;
    }
};

class LEDControl {
    std::string path;
    
public:
    explicit LEDControl(std::string_view p) : path(p) {}
    
    void on() const {
        std::ofstream led(path);
        led << "1";
    }
    
    void off() const {
        std::ofstream led(path);
        led << "0";
    }
};

void blinking_thread(const LEDControl& led) {
    while (running) {
        double freq = current_freq.load();
        
        if (freq <= 0) {
            led.off();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }
        
        double half_period = 1.0 / (freq * 2);
        
        led.on();
        std::this_thread::sleep_for(std::chrono::duration<double>(half_period));
        
        if (!running) break;
        
        led.off();
        std::this_thread::sleep_for(std::chrono::duration<double>(half_period));
    }
}

constexpr double calculate_frequency(int cpu_load) {
    if (cpu_load <= MIN_LOAD) return 0.0;
    if (cpu_load >= MAX_LOAD) return MAX_FREQ;
    
    return MIN_FREQ + (cpu_load - MIN_LOAD) * (MAX_FREQ - MIN_FREQ) / (MAX_LOAD - MIN_LOAD);
}

void signal_handler(int) {
    running = false;
}

void print_help(const char* program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS]\n"
              << "Options:\n"
              << "  -h, --help     Show this help\n"
              << "  -v, --version  Show version\n"
              << "\n"
              << "CPU Monitor LED Blinker\n"
              << "LED: matched by \"" << LED_NAME << "\" under /sys/class/leds/ (edit LED_NAME in main.cpp to change)\n"
              << "Blinking frequency: " << MIN_FREQ << "Hz at " << MIN_LOAD << "% → "
              << MAX_FREQ << "Hz at " << MAX_LOAD << "%\n";
}

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_help(argv[0]);
            return 0;
        }
        if (arg == "-v" || arg == "--version") {
            std::cout << "cpu2led v" << CPU2LED_VERSION << "\n";
            return 0;
        }
    }

    auto led_path = find_led();
    if (led_path.empty()) {
        std::cerr << "Error: no LED matching \"" << LED_NAME << "\" found in /sys/class/leds/\n";
        print_available_leds();
        return 1;
    }
    
    if (geteuid() != 0) {
        std::cerr << "Error: Need root privileges. Run with sudo.\n";
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    LEDControl led(led_path);
    CPUMeasure cpu;
    
    led.off();
    
    std::thread blink_thread(blinking_thread, std::cref(led));
    
    while (running) {
        int cpu_load = cpu.get_usage();
        double new_freq = calculate_frequency(cpu_load);
        current_freq.store(new_freq);
    }
    
    blink_thread.join();
    
    led.off();
    return 0;
}