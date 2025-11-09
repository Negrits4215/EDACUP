// EDACup example

#include <exception>
#include <cmath>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>

#define DEG_TO_RAD (3.1415926535F / 180.0F)

using namespace std;
using json = nlohmann::json;

float dist(float ax, float az, float ballX, float ballZ)
{
    float dx = ax - ballX;
    float dz = az - ballZ;
    return sqrt(dx * dx + dz * dz);
}

// send unified set
void sendSet(float b1x, float b1z, float b1rot, int b1drib, int b1kick,
    float b2x, float b2z, float b2rot, int b2drib, int b2kick)
{
    json msg = {
        {"type","set"},
        {"data",{
            {"homeBot1",{
                {"positionXZ",{b1x,b1z}},
                {"rotationY",b1rot},
                {"dribbler",b1drib},
                {"kick",b1kick},
                {"chirp",0}
            }},
            {"homeBot2",{
                {"positionXZ",{b2x,b2z}},
                {"rotationY",b2rot},
                {"dribbler",b2drib},
                {"kick",b2kick},
                {"chirp",0}
            }}
        }}
    };
    cout << msg.dump() << endl;

    // cerr prints to debug console 
    cerr << "h1rot = " << b1rot << endl;
    cerr << "h2rot = " << b2rot << endl;
}

int main(int argc, char* argv[])
{
    bool isRunning = false;
    bool play = true;
    uint32_t time = 0;

    const float ownGoalX = -((2.19 - 0.022) / 2);
    const float oppGoalX = -ownGoalX;
    const float botDiam = 0.18;
    const float defendX = ownGoalX + 0.25 + (botDiam / 2);

    float ballX;
    float ballZ;

    float ballVelX;
    float ballVelZ;

    float homeBot1X;
    float homeBot1Z;

    float homeBot2X;
    float homeBot2Z;

    float homeBot1Y;
    float homeBot2Y;

    float rival1X;
    float rival1Z;
    float rival2X;
    float rival2Z;

    float dH1;
    float dH2;
    float dR1;
    float dR2;

    float h1targetX;
    float h1targetZ;
    float h1rot;
    float h1drib;
    float h1kick;

    float h2targetX;
    float h2targetZ;
    float h2rot;
    float h2drib;
    float h2kick;


    while (true)
    {
        // Try-catch allows intercepting errors.
        // On error, the catch block is executed.
        try
        {
            string line;
            getline(cin, line);

            json message = json::parse(line);

            string type = message["type"];
            if (type == "start")
                isRunning = true;
            else if (type == "stop")
                isRunning = false;
            else if (type == "state")
            {
                if (isRunning && play)
                {
                    ballX = message["data"]["ball"]["position"][0];
                    ballZ = message["data"]["ball"]["position"][2];

                    ballVelX = message["data"]["ball"]["velocity"][0];
                    ballVelZ = message["data"]["ball"]["velocity"][2];

                    homeBot1X = message["data"]["homeBot1"]["position"][0];
                    homeBot1Z = message["data"]["homeBot1"]["position"][2];

                    homeBot2X = message["data"]["homeBot2"]["position"][0];
                    homeBot2Z = message["data"]["homeBot2"]["position"][2];

                    rival1X = message["data"]["rivalBot1"]["position"][0];
                    rival1Z = message["data"]["rivalBot1"]["position"][2];
                    rival2X = message["data"]["rivalBot2"]["position"][0];
                    rival2Z = message["data"]["rivalBot2"]["position"][2];

                    homeBot1Y = message["data"]["homeBot1"]["position"][1];
                    homeBot2Y = message["data"]["homeBot1"]["position"][1];

                    dH1 = dist(homeBot1X, homeBot1Z, ballX, ballZ);
                    dH2 = dist(homeBot2X, homeBot2Z, ballX, ballZ);
                    dR1 = dist(rival1X, rival1Z, ballX, ballZ);
                    dR2 = dist(rival2X, rival2Z, ballX, ballZ);

                    if(play) {

                        // -----------------------------------------
                        // DEFENDER (homeBot1)
                        // -----------------------------------------
                        h1targetX = homeBot1X;
                        h1targetZ = homeBot1Z;
                        h1rot = 0;
                        h1drib = 0;
                        h1kick = 0;

                        // si pelota pasó la mitad (Z<0) -> chequeo captura
                        if (homeBot1Y > 0.60) {
                            if (ballX < -0.75)
                            {
                                // ir a la pelota
                                h1targetX = ballX;
                                h1targetZ = ballZ;
                                h1rot = atan2(homeBot1X - ballX, homeBot1Z - ballZ);

                                // tomar
                                h1drib = 1;

                                // pasar al compañero
                                if (dH1 < 0.1)
                                {
                                    h1rot = atan2(homeBot1X - homeBot2X, homeBot1Z - homeBot2Z);
                                    h1kick = 1;
                                }
                            }
                            else {
                                h1targetZ = ballZ + ballVelZ * 0.05;
                                h1targetX = defendX + ballVelX * 0.05;
                                h1rot = atan2(homeBot1X - ballX, homeBot1Z - ballZ);
                            }
                        }

                        // -----------------------------------------
                        // ATTACKER (homeBot2)
                        // -----------------------------------------
                        h2targetX = homeBot2X;
                        h2targetZ = homeBot2Z;
                        h2rot = 0;
                        h2drib = 0;
                        h2kick = 0;

                        if (homeBot2Y > 0.60) {
                            if (dH2 < dH1)
                            {
                                if (dH2 < 0.1) {
                                    // toma la pelota
                                    h2drib = 1;

                                    // avanza al arco rival
                                    h2targetX = oppGoalX * 0.8;
                                    h2targetZ = 0; // centrar de a poco

                                    h2rot = atan2(homeBot2X - oppGoalX, homeBot2Z);
                                    cerr << "miro porteria = " << h2rot << endl;

                                    // si nadie puede detener
                                    // criterio simple: rivales más lejos que 0.3m
                                    if (homeBot2X < (oppGoalX - 0.4))
                                    {
                                        h2kick = 1;
                                    }
                                }
                                else {
                                    h2targetX = ballX;
                                    h2targetZ = ballZ;
                                    h2drib = 1;

                                    h2rot = atan2(homeBot2X - ballX, homeBot2Z - ballZ);

                                    cerr << "miro pelota = " << h2rot << endl;

                                }
                            }
                            else
                            {
                                h2targetX = 0;
                                h2targetZ = ballZ;
                                h2rot = atan2(homeBot2X - ballX, homeBot2Z - ballZ);
                            }
                        }

                        sendSet(
                            h1targetX, h1targetZ, h1rot, h1drib, h1kick,
                            h2targetX, h2targetZ, h2rot, h2drib, h2kick
                        );
                    }
                    else if (dH2 < 0.03 || (ballX != 0 || ballZ != 0)) {
                        play = true;
                    }
                }
                
                if (time < 5) {
                    time++;
                }
                else {
                    time = 0;
                }
            }
        }
        catch (exception& error)
        {
            // cerr prints to debug console
            cerr << error.what() << endl;
        }
    }
}
