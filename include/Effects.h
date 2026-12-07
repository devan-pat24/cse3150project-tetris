// Effects.h
// Person B: short-lived visual effects (line-clear flash, particles,
// floating text). Renderer keeps them as std::unique_ptr<Effect> in one
// vector, updates them each frame and drops the finished ones, without
// knowing which kind each one is.
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#ifndef TETRIS_EFFECTS_H
#define TETRIS_EFFECTS_H

#include <string>
#include <vector>

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

namespace tetris {

// Base class: every effect lasts a fixed time. update() advances the clock
// and then calls the subclass's onUpdate() hook; draw() is up to each
// subclass.
class Effect {
public:
    explicit Effect(double durationSeconds);
    virtual ~Effect() = default;

    Effect(const Effect&) = delete;
    Effect& operator=(const Effect&) = delete;

    void update(double deltaSeconds);
    bool isFinished() const;

    virtual void draw() const = 0;

protected:
    // 0 when the effect starts, 1 when it ends.
    float progress() const;

private:
    virtual void onUpdate(double /*deltaSeconds*/) {}

    double duration_;
    double elapsed_ = 0.0;
};

// White bars over the cleared rows that fade out and shrink to a line.
class RowFlash : public Effect {
public:
    // rowTops: screen y of the top of each cleared row.
    explicit RowFlash(std::vector<float> rowTops);
    void draw() const override;

private:
    std::vector<float> rowTops_;
};

// Small squares thrown out of the cleared rows, pulled down by gravity.
class ParticleBurst : public Effect {
public:
    struct Particle {
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f; // pixels per second
        float vy = 0.0f;
        float size = 4.0f;
        ALLEGRO_COLOR color{};
    };

    explicit ParticleBurst(std::vector<Particle> particles);
    void draw() const override;

private:
    void onUpdate(double deltaSeconds) override;

    std::vector<Particle> particles_;
};

// Text that pops in, drifts upward and fades ("TETRIS!", "+800", ...).
class FloatingText : public Effect {
public:
    // font is not owned: Renderer owns it and outlives every effect.
    FloatingText(const ALLEGRO_FONT* font, std::string text, float x, float y,
                 ALLEGRO_COLOR color, double durationSeconds);
    void draw() const override;

private:
    const ALLEGRO_FONT* font_;
    std::string text_;
    float x_;
    float y_;
    ALLEGRO_COLOR color_;
};

} // namespace tetris

#endif // TETRIS_EFFECTS_H
