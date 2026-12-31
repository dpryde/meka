//-----------------------------------------------------------------------------
// MEKA - options.h
// Options Box - Headers
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Data
//-----------------------------------------------------------------------------

struct t_options_resolution
{
    int         w;
    int         h;
    char        label[32];
};

struct t_app_options
{
    t_gui_box * box;
    t_font_id   font_id;
    bool        active;
    std::vector<t_options_resolution> resolutions;
    int         resolution_index;
};

extern t_app_options Options;

//-----------------------------------------------------------------------------
// Functions
//-----------------------------------------------------------------------------

void    Options_Init_Applet     (void);
void    Options_Update          (void);
void    Options_Switch          (void);

//-----------------------------------------------------------------------------
