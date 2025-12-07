#include <iostream>
#include <chrono>
#include <thread>
#include <csignal>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <cmath>

struct SharedData {
    double price;
};

static const char* SHM_NAME = "/btc_price_shm";
static bool keep_running = true;

void handle_sigint(int) {
    keep_running = false;
}

int main() {
    std::signal(SIGINT, handle_sigint);

    int fd = shm_open(SHM_NAME, O_RDONLY, 0666);
    if (fd == -1) {
        std::cerr << "shm_open failed: "
                  << std::strerror(errno) << std::endl;
        return 1;
    }

    void* addr = mmap(nullptr, sizeof(SharedData),
                      PROT_READ, MAP_SHARED, fd, 0);
    if (addr == MAP_FAILED) {
        std::cerr << "mmap failed: " << std::strerror(errno) << std::endl;
        close(fd);
        return 1;
    }

    SharedData* data = static_cast<SharedData*>(addr);

    std::cout << "Reader started\n";

    double prevPrice = std::nan("");
    int reads = 0;
    while (keep_running) {
        double price = data->price;
	if (price != prevPrice) {
	    prevPrice = price;
	    std::cout << "Reader: BTC price = " << price << std::endl;
	    std::cout << "Num reads before change: " << reads << std::endl;;
	    reads = 0;
	}
	reads += 1;
        //std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    std::cout << "Reader stopping.\n";

    munmap(addr, sizeof(SharedData));
    close(fd);


    return 0;
}
