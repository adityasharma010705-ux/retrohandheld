#include "ui_renderer.h"

#define RH_UI_MARGIN 12
#define RH_UI_HEADER_HEIGHT 42
#define RH_UI_FOOTER_HEIGHT 24

int rh_ui_render(const rh_launcher_view_t *view, const rh_ui_draw_ops_t *ops,
                 int screen_width, int screen_height)
{
    if (!view || !ops || !ops->fill_screen || !ops->fill_rect || !ops->draw_text)
        return -1;
    if (screen_width <= 0 || screen_height <= RH_UI_HEADER_HEIGHT + RH_UI_FOOTER_HEIGHT + 2 * RH_UI_MARGIN)
        return -2;

    ops->fill_screen(ops->context, RH_UI_COLOR_BG);
    ops->fill_rect(ops->context, 0, 0, screen_width, RH_UI_HEADER_HEIGHT, RH_UI_COLOR_PANEL);
    ops->draw_text(ops->context, RH_UI_MARGIN, 12, view->title ? view->title : "RetroHandheld",
                   RH_UI_COLOR_TEXT, 2);

    const int footer_y = screen_height - RH_UI_FOOTER_HEIGHT;
    ops->fill_rect(ops->context, 0, footer_y, screen_width, RH_UI_FOOTER_HEIGHT, RH_UI_COLOR_PANEL);
    ops->draw_text(ops->context, RH_UI_MARGIN, footer_y + 6,
                   view->footer ? view->footer : "", RH_UI_COLOR_MUTED, 1);

    if (view->is_home || (view->is_games && view->item_count > 0)) {
        const int available_height = screen_height - RH_UI_HEADER_HEIGHT - RH_UI_FOOTER_HEIGHT;
        const int row_height = available_height / (int)(view->item_count ? view->item_count : 1);
        for (size_t i = 0; i < view->item_count; ++i) {
            const int y = RH_UI_HEADER_HEIGHT + (int)i * row_height;
            const int selected = (int)i == (int)view->selected_index;
            if (selected) {
                ops->fill_rect(ops->context, RH_UI_MARGIN, y + 3,
                               screen_width - 2 * RH_UI_MARGIN, row_height - 6,
                               RH_UI_COLOR_SELECTED);
            }
            ops->draw_text(ops->context, RH_UI_MARGIN + 8, y + row_height / 2 - 4,
                           view->items[i] ? view->items[i] : "",
                           selected ? RH_UI_COLOR_BG : RH_UI_COLOR_TEXT, 1);
        }
    } else {
        ops->draw_text(ops->context, RH_UI_MARGIN, RH_UI_HEADER_HEIGHT + RH_UI_MARGIN,
                       view->message ? view->message : "", RH_UI_COLOR_MUTED, 1);
    }
    return 0;
}
