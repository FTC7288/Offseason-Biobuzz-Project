// Path.h
#pragma once

#include <vector>
#include <array>
#include <concepts>
#include <utility>
#include <cmath>
#include "sdk/headers/navigation/Pose2D.h"

class Path {
private:
    static double binomial(int n, int k);
public:
    std::vector<double> xCoeffs;
    std::vector<double> yCoeffs;
    double startHeading, targetHeading;

    template<typename... Args>
    requires (std::convertible_to<Args, Pose2D> && ...)
    explicit Path(Args&&... points) {

        std::vector<Pose2D> pose_list;
        pose_list.reserve(sizeof...(points));
        (pose_list.emplace_back(std::forward<Args>(points)), ...);

        startHeading = pose_list.at(0).h;
        targetHeading = pose_list.back().h;
        int n = static_cast<int>(pose_list.size()) - 1;
        xCoeffs.clear();
        yCoeffs.clear();

        for (int j = 0; j <= n; j++) {
            double xCoeff = 0;
            double yCoeff = 0;
            for (int i = 0; i <= j; i++) {
                double sign = ((j - i) % 2 == 0) ? 1.0 : -1.0;
                double weight = binomial(n, j) * binomial(j, i) * sign;
                xCoeff += weight * pose_list.at(i).x;
                yCoeff += weight * pose_list.at(i).y;
            }
            xCoeffs.push_back(xCoeff);
            yCoeffs.push_back(yCoeff);
        }
    }
};