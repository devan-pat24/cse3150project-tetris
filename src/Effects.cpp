// Effects.cpp
// Person B: see Effects.h.
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#include "Effects.h"

#include <algorithm>
#include <utility>

#include <allegro5/allegro_primitives.h>

#include "Constants.h"
#include "DrawUtils.h"

namespace tetris {

namespace {

const float ParticleGravity = 900.0f;   // pixels per second squared
const float FloatingTextRise = 48.0f;   // pixels over the whole effect

// Fast at first, slow at the end.
float easeOut(float t) {
    const float inverse = 1.0f - t;
    return 1.0f - inverse * inverse * inverse;
}

} // namespace

// ---------------------------------------------------------------------------
// Effect
// ---------------------------------------------------------------------------

Effect::Effect(double durationSeconds) : duration_(durationSeconds) {}

void Effect::update(double deltaSeconds) {
    elapsed_ += deltaSeconds;
    onUpdate(deltaSeconds);
}

bool Effect::isFinished() const {
    return elapsed_ >= duration_;
}

float Effect::progress() const {
    if (duration_ <= 0.0) {
        return 1.0f;
    }
    return static_cast<float>(std::min(elapsed_ / duration_, 1.0));
}

// ---------------------------------------------------------------------------
// RowFlash
// ---------------------------------------------------------------------------

RowFlash::RowFlash(std::vector<float> rowTops)
    : Effect(0.4), rowTops_(std::move(rowTops)) {}

void RowFlash::draw() const {
    const float t = progress();
    const float alpha = (1.0f - t) * (1.0f - t);
    const float half = static_cast<float>(CellSizePx) / 2.0f;
    const float halfHeight = half * (1.0f - easeOut(t));
    const ALLEGRO_COLOR white = withAlpha(al_map_rgb(255, 255, 255), alpha);

    for (const float top : rowTops_) {
        const float middle = top + half;
        al_draw_filled_rectangle(BoardOriginX, middle - halfHeight,
                                 BoardOriginX + BoardPixelWidth, middle + halfHeight,
                                 white);
    }
}

// ---------------------------------------------------------------------------
// ParticleBurst
// ---------------------------------------------------------------------------

ParticleBurst::ParticleBurst(std::vector<Particle> particles)
    : Effect(1.0), particles_(std::move(particles)) {}

void ParticleBurst::onUpdate(double deltaSeconds) {
    const float dt = static_cast<float>(deltaSeconds);
    for (Particle& p : particles_) {
        p.vy += ParticleGravity * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
    }
}

void ParticleBurst::draw() const {
    const float t = progress();
    const float alpha = 1.0f - t;
    const float shrink = 1.0f - 0.6f * t;

    for (const Particle& p : particles_) {
        const float half = p.size * shrink / 2.0f;
        al_draw_filled_rectangle(p.x - half, p.y - half, p.x + half, p.y + half,
                                 withAlpha(p.color, alpha));
    }
}

// ---------------------------------------------------------------------------
// FloatingText
// ---------------------------------------------------------------------------

FloatingText::FloatingText(const ALLEGRO_FONT* font, std::string text, float x, float y,
                           ALLEGRO_COLOR color, double durationSeconds)
    : Effect(durationSeconds), font_(font), text_(std::move(text)), x_(x), y_(y),
      color_(color) {}

void FloatingText::draw() const {
    const float t = progress();

    // Pop: start at 1.6x and settle to 1x over the first 15%.
    const float popT = std::min(t / 0.15f, 1.0f);
    const float scale = 1.6f - 0.6f * easeOut(popT);
    // Fully visible for the first half, then fade out.
    const float alpha = t < 0.5f ? 1.0f : 1.0f - (t - 0.5f) * 2.0f;
    const float y = y_ - FloatingTextRise * easeOut(t);

    // Scale around the text's own center, on top of whatever transform is
    // already in use (the renderer's screen shake, for example).
    ALLEGRO_TRANSFORM saved;
    al_copy_transform(&saved, al_get_current_transform());

    ALLEGRO_TRANSFORM local;
    al_identity_transform(&local);
    al_scale_transform(&local, scale, scale);
    al_translate_transform(&local, x_, y);
    al_compose_transform(&local, &saved);
    al_use_transform(&local);

    const float lineHeight = static_cast<float>(al_get_font_line_height(font_));
    // Dark copy offset by 2px as a drop shadow, so it reads over any block color.
    al_draw_text(font_, withAlpha(al_map_rgb(0, 0, 0), alpha * 0.8f), 2.0f,
                 -lineHeight / 2.0f + 2.0f, ALLEGRO_ALIGN_CENTRE, text_.c_str());
    al_draw_text(font_, withAlpha(color_, alpha), 0.0f, -lineHeight / 2.0f,
                 ALLEGRO_ALIGN_CENTRE, text_.c_str());

    al_use_transform(&saved);
}

} // namespace tetris
