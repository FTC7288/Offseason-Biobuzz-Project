#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"


using namespace linearOpMode;
using namespace gamepads;
using namespace Robot;



extern "C" void FileOpener(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);

    double values = 0;

    waitForStart();
    while (opModeIsActive())
    {
        telemetry::update();
        gamepads::update();
        CSVLogger::writeCsvDirect("test.csv", values, values, values);
        values++;
    }

    clearSDK(env);
}

//Tel eO p(FileOpener, dummy)