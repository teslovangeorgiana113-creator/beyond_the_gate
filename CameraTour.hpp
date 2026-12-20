#ifndef PG_CAMERA_TOUR_HPP
#define PG_CAMERA_TOUR_HPP

#include <array>
#include <cmath>
#include <cstddef>

namespace gps {

    struct TourPose {
        std::array<float, 3> position;
        std::array<float, 3> target;
    };

    // Positions are in OpenGL coordinates: Y is height, Z = -Blender Y.
    class CameraTour {
    public:
        static const std::array<TourPose, 5>& keyframes() {
            static const std::array<TourPose, 5> points = {{
                // 1. Front of the house.
                {{0.0f, 12.0f, 16.0f}, {-5.0f, 4.0f, 0.0f}},
                // 2. Left side of the house.
                {{-23.0f, 10.0f, 12.0f}, {-5.0f, 4.0f, -4.0f}},
                // 3. Back garden.
                {{-24.0f, 12.0f, -26.0f}, {-7.0f, 3.0f, -17.0f}},
                // 4. Overview of the valley.
                {{18.0f, 12.0f, -32.0f}, {17.0f, 0.0f, -8.0f}},
                // 5. Valley looking towards the gate.
                {{22.0f, 7.0f, 9.0f}, {6.0f, 1.0f, 3.0f}}
            }};
            return points;
        }

        void start() {
            elapsed = 0.0;
            current = keyframes().front();
            active = true;
        }

        void stop() { active = false; }
        bool isActive() const { return active; }
        const TourPose& pose() const { return current; }

        void update(float deltaTime) {
            if (!active || !std::isfinite(deltaTime) || deltaTime <= 0.0f) {
                return;
            }
            //Same protection against pauses/window dragging as manual movement.
            elapsed += deltaTime > 0.05f ? 0.05 : deltaTime;
            //fiecare gtranzitie dureaza 7 secunde -> 28 de secunde in total
            const double secondsPerSegment = 7.0;
            double progress = elapsed / secondsPerSegment;
            //eliminam partea fractionara
            std::size_t segment = static_cast<std::size_t>(progress);
            //5 cadre -> 4 tranzitii
            const auto& points = keyframes();

            //daca am ajuns la ultimul cadru
            if (segment >= points.size() - 1) {
                current = points.back();
                active = false;
                return;
            }

            //calculam progresul in interiorul segmentului (0,1)
            float t = static_cast<float>(progress - segment);
            // Smoothstep: zero speed at both ends of a segment.
            float u = t * t * (3.0f - 2.0f * t);
            //Interpolarea pozitiei si a tintei
            for (std::size_t axis = 0; axis < 3; ++axis) {
                //pos = (1-u) * pos_A + u * pos_B
                current.position[axis] =
                    (1.0f - u) * points[segment].position[axis]
                    + u * points[segment + 1].position[axis];
                //tar = (1-u) * tar_A + u * tar_B
                current.target[axis] =
                    (1.0f - u) * points[segment].target[axis]
                    + u * points[segment + 1].target[axis];
            }
        }

    private:
        bool active = false;//daca turul ruleaza
        double elapsed = 0.0;//timpul acumulat de tur
        TourPose current = keyframes().front();//pozitionarea calculata pentru momentul curent
    };
}

#endif
