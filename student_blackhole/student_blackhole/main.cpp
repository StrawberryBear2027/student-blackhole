#include "cinema.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

constexpr int windowWidth = 1280;
constexpr int windowHeight = 800;
constexpr Rectangle view{30, 111, 866, 520};
constexpr Color ink{8, 13, 23, 255};
constexpr Color panel{17, 25, 39, 255};
constexpr Color border{42, 56, 76, 255};
constexpr Color grid{25, 37, 53, 255};
constexpr Color muted{154, 173, 194, 255};
constexpr Color paper{232, 239, 249, 255};
constexpr Color cyan{101, 222, 209, 255};
constexpr Color amber{255, 179, 104, 255};
constexpr std::array<double, 3> comparisonSteps{0.16, 0.08, 0.04};
constexpr std::array<Color, 3> comparisonColors{amber, cyan, Color{195, 159, 255, 255}};
constexpr const char* settingsFile = "blackhole-settings.txt";

enum class Action { launch, pause, view, lens, quality, compare, reset, save, load, csv, screenshot };

Vector2 screen(bh::Vec3 p) {
    return {463.0f + static_cast<float>(p.x * 13.0), 371.0f - static_cast<float>(p.y * 13.0)};
}

void drawPath(const bh::Trace& trace, std::size_t reveal, Color color, float thickness) {
    const auto size = std::min(reveal, trace.points.size());
    for (std::size_t i = 1; i < size; ++i) {
        DrawLineEx(screen(trace.points[i - 1]), screen(trace.points[i]), thickness, color);
    }
}

class App {
public:
    ~App() {
        if (canvas_.id != 0) {
            UnloadRenderTexture(canvas_);
        }
    }

    bool initialize() {
        canvas_ = LoadRenderTexture(windowWidth, windowHeight);
        return canvas_.id != 0 && cinema_.resize(fullSize);
    }

    bool capture(const char* file) const {
        Image image = LoadImageFromTexture(canvas_.texture);
        if (image.data == nullptr) {
            return false;
        }
        ImageFlipVertical(&image);
        const bool result = ExportImage(image, file);
        UnloadImage(image);
        return result;
    }

    void apply(bh::Params next) {
        bh::constrain(next);
        if (next.mass != params_.mass || next.step != params_.step) {
            fanDirty_ = true;
        }
        if (next.mass != params_.mass || next.impact != params_.impact || next.step != params_.step) {
            traceDirty_ = true;
        }
        if (next.mass != params_.mass || next.impact != params_.impact) {
            compareDirty_ = true;
        }
        if (next.mass != params_.mass || next.inner != params_.inner || next.outer != params_.outer
            || next.brightness != params_.brightness || next.tilt != params_.tilt) {
            cinemaDirty_ = true;
        }
        params_ = next;
    }

    void act(Action action) {
        switch (action) {
        case Action::launch:
            cursor_ = 0.0;
            paused_ = false;
            break;
        case Action::pause:
            paused_ = !paused_;
            break;
        case Action::view:
            cinemaView_ = !cinemaView_;
            cinemaDirty_ = cinemaView_ || cinemaDirty_;
            break;
        case Action::lens:
            lens_ = !lens_;
            cinemaDirty_ = true;
            break;
        case Action::quality: {
            const RasterSize next = cinema_.size().width == fullSize.width ? lowSize : fullSize;
            const bool resized = cinema_.resize(next);
            status_ = resized ? "Render resolution changed" : "Texture creation failed";
            if (resized) {
                cinemaDirty_ = cinemaView_;
            }
            break;
        }
        case Action::compare:
            compare_ = !compare_;
            cinemaView_ = false;
            break;
        case Action::reset:
            apply(bh::Params{});
            cursor_ = 0.0;
            paused_ = false;
            break;
        case Action::save:
            status_ = bh::saveParams(settingsFile, params_) ? "Settings saved" : "Settings save failed";
            break;
        case Action::load: {
            bh::Params loaded = params_;
            if (bh::loadParams(settingsFile, loaded)) {
                apply(loaded);
                status_ = "Settings loaded";
            } else {
                status_ = "Settings invalid or missing. Current values kept.";
            }
            break;
        }
        case Action::csv:
            csvRequested_ = true;
            break;
        case Action::screenshot:
            screenshotRequested_ = true;
            break;
        }
    }

    void input() {
        const std::pair<int, Action> keys[] = {
            {KEY_SPACE, Action::launch}, {KEY_ENTER, Action::pause}, {KEY_TAB, Action::view},
            {KEY_B, Action::lens}, {KEY_Q, Action::quality}, {KEY_T, Action::compare},
            {KEY_R, Action::reset}, {KEY_S, Action::save}, {KEY_L, Action::load},
            {KEY_E, Action::csv}, {KEY_P, Action::screenshot}
        };
        updateSliders();
        for (const auto& key : keys) {
            if (IsKeyPressed(key.first)) {
                act(key.second);
            }
        }
    }

    void update(double frameTime) {
        if (fanDirty_) {
            for (std::size_t i = 0; i < fan_.size(); ++i) {
                fan_[i] = bh::trace(params_, -15.0 + 2.5 * static_cast<double>(i));
            }
            fanDirty_ = false;
        }
        if (traceDirty_) {
            selected_ = bh::trace(params_, params_.impact);
            cursor_ = 0.0;
            traceDirty_ = false;
        }
        if (compare_ && compareDirty_) {
            for (std::size_t i = 0; i < comparison_.size(); ++i) {
                auto trial = params_;
                trial.step = comparisonSteps[i];
                comparison_[i] = bh::trace(trial, trial.impact);
            }
            compareDirty_ = false;
        }
        if (!paused_ && !cinemaView_) {
            cursor_ = std::min(cursor_ + frameTime * 500.0,
                static_cast<double>(selected_.points.size()));
        }
        if (cinemaView_) {
            if (cinemaDirty_) {
                cinema_.invalidate();
                cinemaDirty_ = false;
            }
            cinema_.advance(params_, lens_);
        }
        if (csvRequested_) {
            status_ = bh::exportTrace("trajectory.csv", selected_) ? "Trajectory CSV exported" : "CSV export failed";
            csvRequested_ = false;
        }
    }

    void draw() {
        BeginTextureMode(canvas_);
        ClearBackground(ink);
        DrawText("BLACK HOLE LAB", 30, 24, 30, paper);
        DrawText(cinemaView_ ? "3D  Accretion disk" : "2D  Light trajectories",
            32, 67, 21, amber);

        DrawRectangleRounded({914, 23, 336, 714}, 0.05f, 8, panel);
        drawControls();
        if (cinemaView_) {
            cinema_.draw(view);
            DrawRectangleLinesEx(view, 1, border);
            const auto size = cinema_.size();
            DrawText(TextFormat("%d x %d   |   %d%%   |   Bending %s",
                size.width, size.height, cinema_.rows() * 100 / size.height, lens_ ? "ON" : "OFF"),
                32, 653, 20, cyan);
            if (cinema_.complete()) {
                DrawText(TextFormat("%.1f ms to complete", cinema_.milliseconds()), 32, 682, 16, muted);
            }
        } else {
            drawScience();
        }

        DrawLine(30, 747, 1250, 747, border);
        DrawText(status_.c_str(), 32, 765, 17, paper);
        EndTextureMode();

        BeginDrawing();
        ClearBackground(ink);
        DrawTextureRec(canvas_.texture, {0.0f, 0.0f, static_cast<float>(windowWidth),
            -static_cast<float>(windowHeight)}, {0.0f, 0.0f}, WHITE);
        EndDrawing();
        if (screenshotRequested_) {
            status_ = capture("blackhole.png") ? "Screenshot saved" : "Screenshot failed";
            screenshotRequested_ = false;
        }
    }

    const bh::Params& params() const { return params_; }
    const Cinema& cinema() const { return cinema_; }
    const auto& comparison() const { return comparison_; }
    const std::string& status() const { return status_; }

private:
    void updateSliders() {
        const Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            activeSlider_ = -1;
            for (int i = 0; i < 7; ++i) {
                const float y = 91.0f + 58.0f * i;
                if (CheckCollisionPointRec(mouse, {934.0f, y + 19.0f, 290.0f, 27.0f})) {
                    activeSlider_ = i;
                    break;
                }
            }
        }
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            activeSlider_ = -1;
        }
        if (activeSlider_ < 0) {
            return;
        }
        bh::Params next = params_;
        double* values[] = {&next.mass, &next.impact, &next.inner, &next.outer,
            &next.brightness, &next.tilt, &next.step};
        const double lower[]{0.0, -15.0, bh::captureRadius(next) + 0.5, next.inner + 0.5,
            0.1, 0.06, 0.01};
        const double upper[]{2.5, 15.0, 18.0, 24.0, 5.0, 1.2, 0.3};
        const double t = std::clamp((mouse.x - 940.0) / 274.0, 0.0, 1.0);
        *values[activeSlider_] = lower[activeSlider_] + t * (upper[activeSlider_] - lower[activeSlider_]);
        apply(next);
    }

    void drawControls() const {
        DrawText("Experiment parameters", 940, 49, 19, paper);
        const char* labels[] = {"Mass / M", "Launch offset / L0", "Disk inner / L0",
            "Disk outer / L0", "Disk brightness", "Camera tilt / rad", "2D step / L0"};
        const double values[] = {params_.mass, params_.impact, params_.inner, params_.outer,
            params_.brightness, params_.tilt, params_.step};
        const double lower[]{0.0, -15.0, bh::captureRadius(params_) + 0.5, params_.inner + 0.5,
            0.1, 0.06, 0.01};
        const double upper[]{2.5, 15.0, 18.0, 24.0, 5.0, 1.2, 0.3};

        for (int i = 0; i < 7; ++i) {
            const int y = 91 + i * 58;
            const float filled = static_cast<float>((values[i] - lower[i]) / (upper[i] - lower[i])) * 274.0f;
            DrawText(labels[i], 940, y, 16, muted);
            DrawText(TextFormat("%.3f", values[i]), 1160, y, 16, paper);
            DrawRectangle(940, y + 30, 274, 4, border);
            DrawRectangle(940, y + 30, static_cast<int>(filled), 4, cyan);
            DrawCircleV({940.0f + filled, static_cast<float>(y + 32)}, 6.0f, cyan);
        }

        DrawLine(940, 513, 1214, 513, border);
        DrawText("Tab 2D/3D   B Bend   Q Quality", 940, 528, 16, paper);
        DrawText("Space Launch   Enter Pause", 940, 552, 16, paper);
        DrawText("T Step comparison   R Reset", 940, 576, 16, paper);
        DrawText("S Save   L Load   E CSV   P PNG", 940, 600, 16, paper);
        DrawText("Teaching approximation", 940, 653, 16, amber);
        DrawText("Fixed scale, imposed 2M boundary", 940, 675, 15, muted);
        DrawText("Illustrative disk colors", 940, 697, 15, muted);
    }

    void drawScience() const {
        DrawRectangleRec(view, Color{9, 15, 25, 255});
        BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y),
            static_cast<int>(view.width), static_cast<int>(view.height));
        for (int x = -35; x <= 35; x += 5) {
            DrawLineV(screen({static_cast<double>(x), -22, 0}),
                screen({static_cast<double>(x), 22, 0}), grid);
        }
        for (int y = -20; y <= 20; y += 5) {
            DrawLineV(screen({-35, static_cast<double>(y), 0}),
                screen({35, static_cast<double>(y), 0}), grid);
        }
        const Vector2 center = screen({});
        DrawRing(center, static_cast<float>(params_.inner * 13.0),
            static_cast<float>(params_.outer * 13.0), 0.0f, 360.0f, 128,
            Fade(amber, static_cast<float>(0.11 * params_.brightness)));
        const float radius = static_cast<float>(bh::captureRadius(params_) * 13.0);
        if (radius > 0.0f) {
            DrawCircleV(center, radius, BLACK);
            DrawCircleLinesV(center, radius, amber);
        }

        if (compare_) {
            for (std::size_t i = 0; i < comparison_.size(); ++i) {
                drawPath(comparison_[i], comparison_[i].points.size(), comparisonColors[i],
                    5.0f - 1.5f * static_cast<float>(i));
            }
        } else {
            for (const auto& ray : fan_) {
                drawPath(ray, ray.points.size(), Fade(cyan, 0.25f), 1.0f);
            }
            const auto reveal = std::min(static_cast<std::size_t>(cursor_), selected_.points.size());
            drawPath(selected_, reveal, amber, 2.2f);
            if (reveal > 0) {
                DrawCircleV(screen(selected_.points[reveal - 1]), 4.0f, paper);
            }
        }
        EndScissorMode();
        DrawRectangleLinesEx(view, 1, border);
        DrawText("FIXED SCALE   13 px / L0", 48, 132, 15, muted);

        if (!compare_) {
            DrawText(TextFormat("Outcome: %s   |   %i samples", bh::outcomeName(selected_.outcome),
                static_cast<int>(selected_.points.size())), 32, 653, 20, cyan);
            DrawText("Dark circle: imposed capture boundary", 32, 681, 16, muted);
            return;
        }

        const bool allEscaped = std::all_of(comparison_.begin(), comparison_.end(),
            [](const bh::Trace& ray) { return ray.outcome == bh::Outcome::escaped; });
        for (std::size_t i = 0; i < comparison_.size(); ++i) {
            const auto& ray = comparison_[i];
            const int x = 32 + 278 * static_cast<int>(i);
            DrawText(TextFormat("ds %.2f   %s   %i pts", comparisonSteps[i], bh::outcomeName(ray.outcome),
                static_cast<int>(ray.points.size())), x, 649, 17, comparisonColors[i]);
            if (allEscaped) {
                DrawText(TextFormat("Exit angle %+.6f rad", bh::exitAngle(ray)), x, 674, 16, muted);
            }
        }
        if (allEscaped) {
            const double fine = bh::exitAngle(comparison_.back());
            DrawText(TextFormat("Absolute gap vs ds 0.04:  %.3e (0.16)   %.3e (0.08) rad",
                std::abs(bh::exitAngle(comparison_[0]) - fine),
                std::abs(bh::exitAngle(comparison_[1]) - fine)), 32, 705, 16, paper);
        } else {
            DrawText("Angle comparison requires three escaped rays.", 32, 705, 16, muted);
        }
    }

    bh::Params params_;
    bh::Trace selected_;
    std::array<bh::Trace, 13> fan_;
    std::array<bh::Trace, 3> comparison_;
    Cinema cinema_;
    RenderTexture2D canvas_{};
    double cursor_ = 0.0;
    int activeSlider_ = -1;
    bool fanDirty_ = true;
    bool traceDirty_ = true;
    bool compareDirty_ = true;
    bool cinemaDirty_ = true;
    bool cinemaView_ = false;
    bool lens_ = true;
    bool compare_ = false;
    bool paused_ = false;
    bool csvRequested_ = false;
    bool screenshotRequested_ = false;
    std::string status_ = "Adjust a parameter or launch the selected ray.";
};

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
    std::cout << "PASS " << message << '\n';
}

void completeFrame(App& app) {
    for (int frame = 0; frame < 60 && !app.cinema().complete(); ++frame) {
        app.update(0.0);
        app.draw();
    }
    if (!app.cinema().complete()) {
        throw std::runtime_error("render did not complete");
    }
}

bool identical(const std::vector<Color>& a, const std::vector<Color>& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](Color x, Color y) {
        return x.r == y.r && x.g == y.g && x.b == y.b && x.a == y.a;
    });
}

void reportRender(const App& app, const char* label) {
    const auto size = app.cinema().size();
    std::cout << std::fixed << std::setprecision(2) << label << " " << size.width << "x"
        << size.height << " ms=" << app.cinema().milliseconds() << " M=" << app.params().mass << '\n';
}

void smoke(App& app) {
    app.update(25.0);
    app.draw();
    require(app.capture("01-2d.png"), "2D screenshot");
    app.act(Action::save);
    const auto defaults = app.params();
    auto altered = defaults;
    altered.mass = 1.5;
    altered.impact = -7.0;
    app.apply(altered);
    app.act(Action::load);
    require(app.params() == defaults, "save/load restored all seven parameters");
    app.act(Action::csv);
    app.update(0.0);
    require(app.status() == "Trajectory CSV exported", "E action exported trajectory.csv");

    app.act(Action::view);
    completeFrame(app);
    reportRender(app, "full bending-on");
    const auto highPixels = app.cinema().pixels();
    require(app.capture("02-3d-bend-on.png"), "full 3D screenshot");

    app.act(Action::lens);
    app.update(0.0);
    completeFrame(app);
    require(!identical(highPixels, app.cinema().pixels()), "bending switch changes same-parameter image");
    require(app.capture("03-3d-bend-off.png"), "bending-off screenshot");

    app.act(Action::lens);
    app.act(Action::quality);
    require(app.cinema().size().width == 120 && app.cinema().validDimensions()
        && app.params() == defaults, "Q switched to 120x72 with matched texture and pixels");
    completeFrame(app);
    reportRender(app, "low bending-on");
    require(app.capture("04-3d-low.png"), "low resolution screenshot");
    app.act(Action::quality);
    require(app.cinema().size().width == 240 && app.cinema().validDimensions()
        && app.params() == defaults, "Q switched back to 240x144");
    completeFrame(app);
    require(identical(highPixels, app.cinema().pixels()), "high resolution restored without stale pixels");

    altered = defaults;
    altered.mass = 2.0;
    app.apply(altered);
    app.update(0.0);
    require(app.cinema().rows() > 0 && !app.cinema().complete(), "high render partially complete");
    app.act(Action::quality);
    require(app.cinema().rows() == 0 && app.cinema().validDimensions(), "mid-render Q restarts at row zero");
    app.apply(defaults);
    app.update(0.0);
    completeFrame(app);
    const auto interruptedPixels = app.cinema().pixels();
    app.act(Action::quality);
    app.act(Action::quality);
    completeFrame(app);
    require(identical(interruptedPixels, app.cinema().pixels()), "interrupted frame matches fresh final parameters");

    app.act(Action::quality);
    completeFrame(app);
    require(identical(highPixels, app.cinema().pixels()), "final high-resolution pixels match initial result");
    require(app.capture("05-3d-restored.png"), "restored 3D screenshot");
    app.act(Action::screenshot);
    app.draw();
    require(app.status() == "Screenshot saved", "P action exported blackhole.png");

    app.act(Action::compare);
    altered = defaults;
    altered.impact = 10.0;
    app.apply(altered);
    app.update(0.0);
    app.draw();
    const auto& trials = app.comparison();
    require(std::all_of(trials.begin(), trials.end(), [](const bh::Trace& ray) {
        return ray.outcome == bh::Outcome::escaped;
    }), "T compared three escaping trajectories at b=10");
    require(app.capture("06-step-comparison.png"), "step comparison screenshot");
}

} // namespace

int main(int argc, char* argv[]) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--render") {
        return argc == 3 && exportStill(argv[2], bh::Params{}, true) ? 0 : 1;
    }
    if (!mode.empty() && mode != "--smoke") {
        std::cerr << "Usage: student_blackhole [--smoke | --render output.png]\n";
        return 2;
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(windowWidth, windowHeight, "Black Hole Lab");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(60);

    int result = 0;
    try {
        App app;
        if (!app.initialize()) {
            throw std::runtime_error("could not create initial render texture");
        }
        if (mode == "--smoke") {
            smoke(app);
        } else {
            while (!WindowShouldClose()) {
                app.input();
                app.update(GetFrameTime());
                app.draw();
            }
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    CloseWindow();
    return result;
}
