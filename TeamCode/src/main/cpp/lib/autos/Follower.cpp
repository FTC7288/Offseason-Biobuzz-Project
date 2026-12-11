#include "Follower.h"


Follower::Follower(MecanumChassis* robotChassis, SparkFunOTOS* otos, PIDF* drivePidf, PIDF* headingPidf)
    : robotChassis(robotChassis), otos(otos), drivePidf(drivePidf), headingPidf(headingPidf)
    {}

void Follower::setFollowerOffset(const Pose2D *offset)
{
    this->offset.x = offset->x;
    this->offset.y = offset->y;
    this->offset.h = offset->h;
}

void Follower::setFollowerPosition(const Pose2D *pose)
{
    Pose2D setPose {pose->x + offset.x, pose->y + offset.y, normalizeAnglePiToPi(pose->h + offset.h - M_PI_2)};
    otos->setPosition(&setPose);
}

bool Follower::isDone() const
{
    double distToEnd = std::hypot(endPose.x - otosPose.x, endPose.y - otosPose.y);
    return (curT >= 0.97) && (distToEnd < 5);
}

// TODO: Make tangetial heading type useful in some way
void Follower::update()
{
    if (curPath == nullptr) return;

    auto pos = otos->getPosition();
    otosPose.x = pos->x;
    otosPose.y = pos->y;
    otosPose.h = pos->h;

    curT = getCurT(otosPose.x, otosPose.y);

    double nextPointT = std::min(1.0, curT + nextT);
    targetX = evalPoly(curPath->xCoeffs, nextPointT);
    targetY = evalPoly(curPath->yCoeffs, nextPointT);

    double deltaX = targetX - otosPose.x;
    double deltaY = targetY - otosPose.y;
    double targetDistanceError = std::hypot(deltaX, deltaY);
    distanceErrorTotal = std::hypot(endPose.x - otosPose.x, endPose.y - otosPose.y);

    power = drivePidf->update(0,distanceErrorTotal);
    power = (power > 0) ? std::min(power, maxSpeed) : std::max(power, -maxSpeed);


    if (distanceErrorTotal > 1e-6)
    {
        driveX = (deltaX / targetDistanceError) * power;
        driveY = (deltaY / targetDistanceError) * power;
    }

    double headingError = normalizeAnglePiToPi((curPath->targetHeading + offset.h - M_PI_2) - otosPose.h);
    double turnPower = headingPidf->update(0, headingError);

    if (isDone()) {
        driveX = 0;
        driveY = 0;
        turnPower = 0;
    }

    robotChassis->driveFieldCentric(driveY, driveX, turnPower, otosPose.h + M_PI_2);
}


void Follower::followPath(std::unique_ptr<Path> path, HeadingType headingType, double maxSpeed)
{
    this->maxSpeed = maxSpeed;
    this->headingType = headingType;
    curPath = std::move(path);
    endPose.x = evalPoly(curPath->xCoeffs, 1);
    endPose.y = evalPoly(curPath->yCoeffs, 1);
}


double Follower::evalPoly(const std::vector<double> &coeffVec, double t)
{
    int n = static_cast<int>(coeffVec.size()) - 1;
    double result = coeffVec.at(n);
    for (int i = n-1; i >= 0; i--) {
        result = result * t + coeffVec.at(i);
    }
    return result;
}

double Follower::evalPolyFirstDerivative(const std::vector<double> &coeffVec, double t) {
    if (coeffVec.size() < 2) return 0;
    int n = static_cast<int>(coeffVec.size()) - 1;
    double result = n * coeffVec[n];
    for (int i = n - 1; i >= 1; i--) {
        result = result * t + i * coeffVec[i];
    }
    return result;
}

double Follower::evalPolySecondDerivative(const std::vector<double> &coeffVec, double t) {
    if (coeffVec.size() < 3) return 0;
    int n = static_cast<int>(coeffVec.size()) - 1;
    double result = n * (n - 1) * coeffVec[n];
    for (int i = n - 1; i >= 2; i--) {
        result = result * t + i * (i - 1) * coeffVec[i];
    }
    return result;
}

double Follower::f(double t, double x, double y)
{
    return (evalPoly(curPath->xCoeffs, t) - x) * evalPolyFirstDerivative(curPath->xCoeffs, t)
    + (evalPoly(curPath->yCoeffs, t) - y) * evalPolyFirstDerivative(curPath->yCoeffs, t);
}

double Follower::fPrime(double t, double x, double y)
{
    double dx = evalPolyFirstDerivative(curPath->xCoeffs, t);
    double dy = evalPolyFirstDerivative(curPath->yCoeffs, t);
    double ddx = evalPolySecondDerivative(curPath->xCoeffs, t);
    double ddy = evalPolySecondDerivative(curPath->yCoeffs, t);
    return (dx*dx) + (evalPoly(curPath->xCoeffs, t) - x) * ddx + (dy*dy) + (evalPoly(curPath->yCoeffs, t) - y) * ddy;
}

double Follower::getCurT(double x, double y)
{
    constexpr double NUM_ITERATIONS = 50;
    double bestT = 0;
    double bestD2 = std::numeric_limits<double>::max();
    for (double i = 0; i < NUM_ITERATIONS; i += 1)
    {
        double tI = i / NUM_ITERATIONS;
        double dx = evalPoly(curPath->xCoeffs, tI) - x;
        double dy = evalPoly(curPath->yCoeffs, tI) - y;
        double d2 = (dx*dx) + (dy*dy);
        if (d2 < bestD2)
        {
            bestT = tI;
            bestD2 = d2;
        }
    }

    double t = bestT;
    for (int i = 0; i < NUM_ITERATIONS; i++)
    {
        double ft = f(t, x, y);
        double fpt = fPrime(t, x, y);
        if (std::abs(ft) < 1e-10) break;

        double dt = ft / fpt;
        t -= dt;
        if (t < 0) t = 0;
        if (t > 1) t = 1;

        if (std::abs(dt) < 1e-10) break;
    }

    std::list<double> candidates {0,t,1};
    for (double tc : candidates)
    {
        double dx = evalPoly(curPath->xCoeffs, tc) - x;
        double dy = evalPoly(curPath->yCoeffs, tc) - y;
        double d2 = (dx*dx) + (dy*dy);
        if (d2 < bestD2)
        {
            bestT = tc;
            bestD2 = d2;
        }
    }
    return bestT;
}

double Follower::normalizeAnglePiToPi(double angle)
{
    constexpr double PI_2 = 2 * M_PI;
    return std::remainder(angle, PI_2);
}

double Follower::normalizeAngleZeroToTwoPi(double angle)
{
    constexpr double PI_2 = 2 * M_PI;
    angle = std::fmod(angle, PI_2);
    if (angle < 0.0) angle += PI_2;
    if (angle >= PI_2) angle = 0.0;
    return angle;
}










