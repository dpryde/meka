//-----------------------------------------------------------------------------
// MEKA - options.c
// Options Box - Code
//-----------------------------------------------------------------------------

#include "shared.h"
#include "desktop.h"
#include "app_options.h"
#include "app_filebrowser.h"
#include "g_widget.h"
#include "palette.h"
#include "video.h"

//-----------------------------------------------------------------------------
// Data
//-----------------------------------------------------------------------------

t_app_options Options;

//-----------------------------------------------------------------------------
// Definitions
//-----------------------------------------------------------------------------

#define OPTIONS_PAD_X           (6)
#define OPTIONS_PAD_Y           (6)

//-----------------------------------------------------------------------------
// Forward Declaration
//-----------------------------------------------------------------------------

static void     Options_Layout(t_app_options *app, bool setup);
static void     Options_BuildResolutionList(t_app_options *app);
static void     Option_Change_Resolution(t_widget* w);

//-----------------------------------------------------------------------------
// Functions
//-----------------------------------------------------------------------------

static void    Option_Switch_Uses_VLFN()
{
    FB_Load_Directory();
}

static void    Option_Switch_NES_Crap()
{
    g_config.enable_NES = FALSE;
    Msg(MSGT_STATUS_BAR, "%s", Msg_Get(MSG_NES_Deny_Facts));
}

void    Options_Init_Applet()
{
    // Create box
    t_frame frame;
    frame.pos.x     = 437;
    frame.pos.y     = 102;
    frame.size.x    = 400;
    frame.size.y    = 245;
    Options.box = gui_box_new(&frame, Msg_Get(MSG_Options_BoxTitle));
    Desktop_Register_Box("OPTIONS", Options.box, 0, &Options.active);

    // Layout
    Options_BuildResolutionList(&Options);
    Options_Layout(&Options, TRUE);

    // Setup other members
    Options.active = FALSE;
}

static void     Options_Layout_AddLine(t_app_options* app, bool setup, t_frame *frame, const char *text, bool *v, void (*func)())
{
    frame->pos.x = OPTIONS_PAD_X;
    if (setup)
        widget_checkbox_add(Options.box, frame, v, (t_widget_callback)func); // FIXME: Cast
    frame->pos.x += frame->size.x + Font_TextWidth(app->font_id, " ");
    Font_Print(app->font_id, text, frame->pos.x, frame->pos.y+2, COLOR_SKIN_WINDOW_TEXT);
    frame->pos.y += (int)(Font_Height(app->font_id) * 1.3f);
}

static bool     Options_Resolution_Less(const t_options_resolution& a, const t_options_resolution& b)
{
    if (a.w != b.w)
        return a.w < b.w;
    return a.h < b.h;
}

static void     Options_BuildResolutionList(t_app_options* app)
{
    app->resolutions.clear();

    for (size_t i = 0; i < g_video.display_modes.size(); i++)
    {
        const int w = g_video.display_modes[i].w;
        const int h = g_video.display_modes[i].h;
        if (w <= 0 || h <= 0 || w * 3 != h * 4)
            continue;

        t_options_resolution r;
        r.w = w;
        r.h = h;
        r.label[0] = 0;
        app->resolutions.push_back(r);
    }

    // Keep the currently configured resolution selectable even if it is not enumerated
    // (including a legacy non-4:3 setting from an existing configuration).
    bool found_current = false;
    for (size_t i = 0; i < app->resolutions.size(); i++)
        if (app->resolutions[i].w == g_config.video_mode_gui_res_x && app->resolutions[i].h == g_config.video_mode_gui_res_y)
            found_current = true;
    if (!found_current)
    {
        t_options_resolution r;
        r.w = g_config.video_mode_gui_res_x;
        r.h = g_config.video_mode_gui_res_y;
        r.label[0] = 0;
        app->resolutions.push_back(r);
    }

    std::sort(app->resolutions.begin(), app->resolutions.end(), Options_Resolution_Less);
    app->resolutions.erase(std::unique(app->resolutions.begin(), app->resolutions.end(), [](const t_options_resolution& a, const t_options_resolution& b) {
        return a.w == b.w && a.h == b.h;
    }), app->resolutions.end());

    app->resolution_index = 0;
    for (size_t i = 0; i < app->resolutions.size(); i++)
    {
        t_options_resolution& r = app->resolutions[i];
        snprintf(r.label, sizeof(r.label), "%dx%d", r.w, r.h);
        if (r.w == g_config.video_mode_gui_res_x && r.h == g_config.video_mode_gui_res_y)
            app->resolution_index = (int)i;
    }
}

static void     Option_Change_Resolution(t_widget* w)
{
    const int index = widget_dropdown_get_value(w);
    if (index < 0 || index >= (int)Options.resolutions.size())
        return;

    const t_options_resolution& r = Options.resolutions[index];
    Video_RequestGuiResolution(r.w, r.h);
}

static void     Options_Layout_AddDropdown(t_app_options* app, bool setup, t_frame *frame, const char *text)
{
    const int old_size_x = frame->size.x;
    const int old_size_y = frame->size.y;

    frame->pos.x = OPTIONS_PAD_X;
    frame->size.x = 110;
    frame->size.y = Font_Height(app->font_id) + 2;
    if (setup)
    {
        std::vector<const char*> labels;
        for (size_t i = 0; i < app->resolutions.size(); i++)
            labels.push_back(app->resolutions[i].label);
        widget_dropdown_add(Options.box, frame, app->font_id, labels.data(), (int)labels.size(), &app->resolution_index, Option_Change_Resolution);
    }
    frame->pos.x += frame->size.x + Font_TextWidth(app->font_id, " ");
    Font_Print(app->font_id, text, frame->pos.x, frame->pos.y + 2, COLOR_SKIN_WINDOW_TEXT);
    frame->pos.y += (int)(Font_Height(app->font_id) * 1.3f);

    frame->size.x = old_size_x;
    frame->size.y = old_size_y;
}

static void     Options_Layout(t_app_options* app, bool setup)
{
    app->font_id = (t_font_id)g_config.font_options;

    t_frame frame;

    al_set_target_bitmap(app->box->gfx_buffer);
    al_clear_to_color(COLOR_SKIN_WINDOW_BACKGROUND);

    if (setup)
    {
        // Add closebox widget
        widget_closebox_add(Options.box, (t_widget_callback)Options_Switch);

        // Add close button
        frame.size.x = Font_TextWidth(app->font_id, Msg_Get(MSG_Options_Close))+15;
        frame.size.y = Font_Height(app->font_id)*2;
        frame.pos.x = Options.box->frame.size.x - frame.size.x - OPTIONS_PAD_X;
        frame.pos.y = Options.box->frame.size.y - frame.size.y - OPTIONS_PAD_Y;
        widget_button_add(Options.box, &frame, 1, (t_widget_callback)Options_Switch, app->font_id, Msg_Get(MSG_Options_Close));
    }

    // Draw option lines
    frame.pos.x = Font_Height(app->font_id)-2;
    frame.pos.y = OPTIONS_PAD_Y;
    frame.size.x = Font_Height(app->font_id);
    frame.size.y = Font_Height(app->font_id);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_BIOS_Enable),                &g_config.enable_BIOS,                   NULL);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_DB_Display),                 &g_config.fb_uses_DB,                    Option_Switch_Uses_VLFN);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_Product_Number),             &g_config.show_product_number,           NULL);
    //Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_Bright_Palette),           &g_config.palette_type,                  Palette_Emu_Reload);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_Allow_Opposite_Directions),  &g_config.allow_opposite_directions,     NULL);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_Load_Close),                 &g_config.fb_close_after_load,           NULL);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_Load_FullScreen),            &g_config.fullscreen_after_load,         NULL);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_FullScreen_Messages),        &g_config.show_fullscreen_messages,      NULL);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_GUI_VSync),                  &g_config.video_mode_gui_vsync,          NULL);
    Options_Layout_AddDropdown(app, setup, &frame, Msg_Get(MSG_Options_GUI_Resolution));
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_Capture_Crop_Align),         &g_config.capture_crop_align_8x8,        NULL);
    Options_Layout_AddLine(app, setup, &frame, Msg_Get(MSG_Options_NES_Enable),                 &g_config.enable_NES,                    Option_Switch_NES_Crap);
}

void    Options_Update(void)
{
    t_app_options *app = &Options;  // Global instance

    // Skip update if not active
    if (!app->active)
        return;

    // If skin has changed, redraw everything
    if (app->box->flags & GUI_BOX_FLAGS_DIRTY_REDRAW_ALL_LAYOUT)
    {
        Options_Layout(app, FALSE);
        app->box->flags &= ~GUI_BOX_FLAGS_DIRTY_REDRAW_ALL_LAYOUT;
    }
}

void    Options_Switch()
{
    Options.active ^= 1;
    gui_box_show(Options.box, Options.active, TRUE);
    gui_menu_toggle_check(menus_ID.file, 8);
}

//-----------------------------------------------------------------------------

