#pragma once
#include "game.h"
namespace post {
struct Express {
    int code=0;
    Sample input;
    Script solution;
};
// The same puzzle and four-digit code recreate the same data without a server.
Express makeExpress(const Level& level,int code);
QString expressName(int code);
} // namespace post
