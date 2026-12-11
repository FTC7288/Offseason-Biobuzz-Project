#include "CSVLogger.h"


void CSVLogger::writeCsvDirect(const char * fileName, double timestamp, double x, double y)
{
    std::filesystem::path dir = "/sdcard/Download";
    std::filesystem::create_directories(dir);

    std::filesystem::path csvFile = dir / fileName;
    bool isNew = !std::filesystem::exists(csvFile);

    std::ofstream file(csvFile, std::ios::app);
    if (file.is_open()) {
        if (isNew) {
            file << "Timestamp,X,Y\n";
        }
        file << timestamp << "," << x << "," << y << "\n";
    }
}