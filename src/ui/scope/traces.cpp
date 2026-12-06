#include "openosc/ui/scope/painter.hpp"
#include "openosc/i18n/text.hpp"
#include "openosc/ui/render_idle.hpp"
#include "trace_geometry.hpp"
#include "src/draw/lv_draw_private.h"

namespace openosc::plot {
namespace {
static_assert(LV_USE_OS == LV_OS_NONE);

struct TraceTask {
    lv_draw_sw_callback_dsc_t descriptor{};
    const Trace *trace;
    Statistics *statistics;
    uint32_t color;
    unsigned columns;
    Style style;
    bool center;
    int16_t offset;

    // Release the two path buffers before entering the render idle service.
    __attribute__((noinline)) void draw(lv_draw_task_t *task) const {
        auto origin = task->area;
        origin.y1 += offset;
        Path path(task, origin, color, *statistics);
        Path extrema(task, origin, color, *statistics);
        traceGeometry(*trace, columns, style, center, path, extrema);
    }

    static void render(lv_draw_task_t *task, const lv_draw_sw_callback_dsc_t *descriptor) {
        reinterpret_cast<const TraceTask *>(descriptor)->draw(task);
#if defined(OPENOSC_APPLICATION)
        RenderIdle::run(lv_tick_get());
#endif
    }
};
} // namespace

void Painter::trace(const Trace &trace, uint32_t color, uint8_t opacity, unsigned width, Style style,
                    int offset, bool center) {
    if (!trace.enabled || !opacity)
        return;
    if (width == 1 && opacity == LV_OPA_COVER && layer_->color_format == LV_COLOR_FORMAT_RGB565) {
        // The projected trace stays alive and stable throughout this refresh.
        TraceTask task{{}, &trace, &model_.statistics(), color, model_.viewport().width, style, center, int16_t(offset)};
        task.descriptor.base.dsc_size = sizeof(task);
        task.descriptor.render = TraceTask::render;
        lv_draw_sw_callback(layer_, &area_, &task.descriptor);
        return;
    }
    queueTrace(trace, color, opacity, width, style, offset, center);
}

// Submission can dispatch the callback immediately. Keep the queued path
// buffers off that call stack when the callback path is selected.
__attribute__((noinline)) void Painter::queueTrace(const Trace &trace, uint32_t color, uint8_t opacity,
                                                   unsigned width, Style style, int offset, bool center) {
    auto origin = area_;
    origin.y1 += offset;
    Path path(layer_, origin, color, opacity, width, model_.statistics());
    Path extrema(layer_, origin, color, opacity, width, model_.statistics());
    traceGeometry(trace, model_.viewport().width, style, center, path, extrema);
}
void Painter::xy(const Point *points, unsigned count, uint32_t color, uint8_t opacity, unsigned width,
                 Style style) {
    if (!opacity)
        return;
    Path path(layer_, area_, color, opacity, width, model_.statistics());
    xyGeometry(points, count, style, path);
}
// Draw the stored points directly, with no full Trace reconstruction on the render stack.
__attribute__((noinline)) void Painter::drawSecondReference(uint32_t color) {
    auto origin = area_;
    origin.y1 += model_.referenceOffset(1);
    Path path(layer_, origin, color, 190, 1, model_.statistics());
    const auto *points = model_.secondReferencePoints();
    for (unsigned x = 0; x < model_.viewport().width; ++x) {
        if (points[x] == Missing) path.gap();
        else path.vertex(x, points[x]);
    }
}
void Painter::traces() {
    const auto &o = model_.options();
    const auto &s = model_.storage();
    if (o.persistenceMs) persistence();
    if (o.mode == Mode::XY) {
        if (!model_.xyCount()) {
            text(tr(TextId::PlotXyNeedsBoth), 8, 18, palette_.readout, 180);
            return;
        }
        if (o.glow) glow(0);
        xy(s.xy, model_.xyCount(), traceColor(0), o.channels[0].opacity, o.channels[0].width, o.style); // CH1's trace.
        return;
    }
    for (unsigned c = 0; c < 2; ++c)
        if (model_.hasReference(c)) {
            const unsigned choice = o.referenceColors[c];
            const uint32_t color = choice ? Options::ReferenceColors[choice] : palette_.reference;
            if (c) drawSecondReference(color);
            else trace(model_.firstReference(), color, 190, 1, Style::Vectors, model_.referenceOffset(c), true);
        }
    // Each layer back to front: the selected channel last, over the other.
    const auto order = model_.traceOrder();
    if (o.glow)
        for (const unsigned c : order)
            if (c < 2 && !densityShown(c)) glow(c);
    for (const unsigned c : order) {
        if (c == MathView::TraceIndex) {
            if (o.showsMath()) trace(s.traces[c], palette_.math, 220, 1, o.style);
            continue;
        }
        const auto &channel = o.channels[c];
        const uint32_t color = traceColor(c);
        const int offset = model_.positionOffset(c);
        if (o.peakHold)
            trace(s.peaks[c], color, 65U * channel.opacity / 255, 1, Style::Envelope, offset);
        // A graded channel is its density, the newest record included; with none yet (cleared by a
        // change of the view, or held before a record), its trace.
        if (densityShown(c)) density(c);
        else trace(s.traces[c], color, channel.opacity, channel.width, o.style, offset);
    }
    if (o.showsMath() && !s.traces[MathView::TraceIndex].enabled)
        text(tr(TextId::PlotMathUnavailable), 8, 3 + counterHeight_, palette_.math, 120);
    for (unsigned slot = 0; slot < 2; ++slot) {
        const unsigned c = palette_.view.input(slot);
        if (!model_.hasReference(c)) continue;
        const unsigned color = model_.options().referenceColors[c];
        text(slot ? "REF2" : "REF1", model_.viewport().width - 35 * (2 - slot), 3,
             color ? Options::ReferenceColors[color] : palette_.reference, 35);
    }
    if (o.averaging > 1)
        text("AVG", 8, model_.viewport().height - 14, palette_.readout, 30);
}
} // namespace openosc::plot
