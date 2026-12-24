#pragma once

#include <algorithm>
#include <cmath>

// Server-side planar motion in metres. The match owns stance, requested speed,
// collisions and the vertical jump arc. No input history travels to clients.
namespace Watch::Footwork
{
    struct Delta { float x = 0, y = 0; };

    struct State
    {
        float speed() const { return std::sqrt(vx*vx + vy*vy); }
        Delta velocity() const { return {vx,vy}; }

        Delta step(float wishX, float wishY, float requestedSpeed, bool grounded, float dt)
        {
            pending = {};
            if (!(dt > 0) || !std::isfinite(dt)) return {};
            if (!std::isfinite(wishX) || !std::isfinite(wishY) || !std::isfinite(requestedSpeed))
            {
                vx = vy = 0;
                return {};
            }

            const float size = std::sqrt(wishX*wishX + wishY*wishY);
            const bool moving = size > .0001f && requestedSpeed > 0;
            const float x = moving ? wishX / size : 0.f, y = moving ? wishY / size : 0.f;
            const float goal = moving ? requestedSpeed * std::min(1.f,size) : 0.f;
            if (!grounded || !moving)
            {
                // Air control can only bend the velocity a little each tick.
                // Releasing the keys in a jump keeps the takeoff momentum.
                const float tx = x*goal, ty = y*goal;
                const float dx = vx-tx, dy = vy-ty;
                float error = std::sqrt(dx*dx + dy*dy);
                if (error < .0001f)
                {
                    vx = tx; vy = ty;
                    return pending = {tx*dt, ty*dt};
                }
                const float ux = dx/error, uy = dy/error;
                const float distance = evolve(error,0.f,dt,grounded ? 28.f : moving ? 1.4f : .14f,
                                              grounded ? 66.f : 6.5f);
                vx = tx + ux*error;
                vy = ty + uy*error;
                return pending = {tx*dt + ux*distance, ty*dt + uy*distance};
            }

            // Resolve the carried velocity in the new direction of travel.
            // Feet grip across a turn more strongly than they accelerate ahead.
            float forward = vx*x + vy*y, lateral = vy*x - vx*y;
            const float across = evolve(lateral,0.f,dt,24.f,60.f);
            float along = 0;
            if (forward < 0)
            {
                // Braking to a stop and pushing off can occur in the same tick.
                const float stop = std::min(dt,-forward / 66.f);
                along = stop*(forward + 33.f*stop);
                forward = std::min(0.f,forward + 66.f*stop);
                dt -= stop;
            }
            const bool braking = forward > goal;
            along += evolve(forward,goal,dt,braking ? 22.f : 17.f,braking ? 53.f : 39.f);
            vx = x*forward - y*lateral;
            vy = y*forward + x*lateral;
            return pending = {x*along - y*across, y*along + x*across};
        }

        // Feed the movement accepted by Match::move back into the integrator.
        // Lose only velocity into the obstacle. A sideways slide is preserved
        // and a correction from a round prop can never inject extra speed.
        void resolve(float actualDx, float actualDy)
        {
            const float nx = pending.x-actualDx, ny = pending.y-actualDy;
            pending = {};
            const float length2 = nx*nx + ny*ny;
            if (!std::isfinite(length2)) { vx = vy = 0; return; }
            if (length2 <= 1.e-10f) return; // Float roundoff near the edge of the valley.
            const float into = vx*nx + vy*ny;
            if (into <= 0) return;
            if (actualDx == 0 && actualDy == 0) { vx = vy = 0; return; }
            const float scale = into / length2;
            vx -= scale*nx;
            vy -= scale*ny;
        }

    private:
        float vx = 0, vy = 0;
        Delta pending;

        // Integrate a limited acceleration followed by an exponential ease
        // into the target. Integrate distance over both portions, rather than
        // multiplying the final speed by the duration of the whole step.
        static float evolve(float& velocity, float goal, float dt, float rate, float limit)
        {
            const float difference = goal-velocity;
            const float linear = std::clamp((std::abs(difference)-limit/rate)/limit,0.f,dt);
            const float gain = std::copysign(limit*linear,difference);
            const float distance = (velocity + .5f*gain)*linear;
            velocity += gain;
            dt -= linear;
            const float change = (goal-velocity)*-std::expm1(-rate*dt);
            velocity += change;
            if (std::abs(goal-velocity)<.001f) velocity = goal;
            return distance + goal*dt - change/rate;
        }
    };
}
