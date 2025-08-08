/* See LICENSE file for copyright and license details. */

#include <X11/XF86keysym.h>
#include <X11/Xutil.h>

/* appearance */
static const unsigned int borderpx = 1; /* border pixel of windows */
static const Gap default_gap = {.isgap = 2, .realgap = 5, .gappx = 5};
static const unsigned int gappx = 0;
static const unsigned int snap = 32; /* snap pixel */
static const unsigned int systraypinning =
    0; /* 0: sloppy systray follows selected monitor, >0: pin systray to monitor
          X */
static const unsigned int systrayonleft =
    0;                                        /* 0: systray in the right corner, >0: systray on left of status text */
static const unsigned int systrayspacing = 2; /* systray spacing */
static const int systraypinningfailfirst =
    1;                             /* 1: if pinning fails, display systray on the first monitor, False:
                                      display systray on the last monitor*/
static const int showsystray = 1;  /* 0 means no systray */
static const int vertpad = 0;      /* vertical padding of bar */
static const int sidepad = 0;      /* horizontal padding of bar */
static const int showbar = 1;      /* 0 means no bar */
static const int topbar = 1;       /* 0 means bottom bar */
static const int horizpadbar = 15; /* horizontal padding for statusbar */
static const int vertpadbar = 10;  /* vertical padding for statusbar */
static const char *fonts[] = {
    "JetBrainsMono Nerd Font:style=bold:size=10",
    "monospace:size=10:antialias=true:autohint=true"};
static const char dmenufont[] =
    "jetBrainsMono Nerd Font Mono:style:bold:size=10";
static const char col_gray1[] = "#252525";
static const char col_green[] = "#00f318";
static const char col_gray2[] = "#444444";
static const char col_gray3[] = "#bbbbbb";
static const char col_gray4[] = "#eeeeee";
static const char col_cyan[] = "#225b68";
static const char col_black[] = "#000000";
static const char col_red[] = "#ff0000";
static const char col_blue[] = "#0084ffff";
static const char col_pink[] = "#bb00ff";
static const char col_orange[] = "#e58d00";
static const char col_yellow[] = "#ffff00";
static const char col_white[] = "#ffffff";
static const char col_lightgray[] = "#505055";
static const char *mutevol[] = {"/usr/bin/pactl", "set-sink-mute", "0",
                                "toggle", NULL};
static const char *upvol[] = {"/usr/bin/pactl", "set-sink-volume", "0", "+5%",
                              NULL};
static const char *downvol[] = {"/usr/bin/pactl", "set-sink-volume", "0", "-5%",
                                NULL};

#define NUMCOLORS 5
static const char *colors[NUMCOLORS][3] = {
    /*               fg         bg         border   */
    [SchemeNorm]   =    {col_gray3, col_gray1, col_gray1},
    [SchemeSel]    =    {col_gray4, col_gray1, col_gray2},
    [SchemeWarn]   =    {col_black, col_yellow, col_red},
    [SchemeUrgent] =    {col_white, col_red, col_red},
    [SchemeHid]    =    {col_cyan,  col_gray1, col_cyan  },
};
/* Select the font index for you statusbar
 * the index is zero based*/
static const int statusfontindex = 0;
/* tagging */
static const char *tags[] = {"󰞷", "", "", "󰎌", "󰬾", "󰬿", "󰭀", "󰭁", "󰭂"};
static const char *tagsalt[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9"};
static const int momentaryalttags = 0; /* 1 means alttags will show only when key is held down*/

// static char *tags[] = {"", "", "", "", ""};

static const unsigned int ulinepad = 5;     /* horizontal padding between the underline and tag */
static const unsigned int ulinestroke = 2;  /* thickness / height of the underline */
static const unsigned int ulinevoffset = 0; /* how far above the bottom of the bar the line should appear */
static const int ulineall = 0;              /* 1 to show underline on all tags, 0 for just the active ones */

static const Rule rules[] = {
    /* xprop(1):
     *	WM_CLASS(STRING) = instance, class
     *	WM_NAME(STRING) = title
     */
    /* class      instance    title       tags mask     isfloating   monitor */
    {"Code",      NULL,       NULL,       0,            0,          -1},
    {"Alacritty", NULL,       NULL,       0,            0,          -1},
    {"Kitty",     NULL,       NULL,       0,            0,          -1},
    {"Vivaldi",   NULL,       NULL,       1 << 1,       0,          -1},
    {"Chromium",  NULL,       NULL,       1 << 1,       0,          -1},
    {"dolphin",   NULL,       NULL,       1 << 2,       0,          -1},
    {"Spotify",   NULL,       NULL,       1 << 3,       0,          -1},
};

/* layout(s) */
static int attachbelow = 1;

static const float mfact = 0.55; /* factor of master area size [0.05..0.95] */
static const int nmaster = 1;    /* number of clients in master area */
static const int resizehints =
    1; /* 1 means respect size hints in tiled resizals */
static const int lockfullscreen =
    1; /* 1 will force focus on the fullscreen window */

#include "fibonacci.c"

static const Layout layouts[] = {
    /* symbol     arrange function */
    {"[tile]", tile}, /* first entry is default */
    {"><>", NULL}, /* no layout function means floating behavior */
    {"[M]", monocle},
    {"[@]", spiral},
    {"[\\]", dwindle},
};

/* key definitions */
#define MODKEY Mod4Mask
#define TAGKEYS(KEY, TAG)                                          \
    {MODKEY, KEY, view, {.ui = 1 << TAG}},                         \
        {MODKEY | ControlMask, KEY, toggleview, {.ui = 1 << TAG}}, \
        {MODKEY | ShiftMask, KEY, tag, {.ui = 1 << TAG}},          \
        {MODKEY | ControlMask | ShiftMask, KEY, toggletag, {.ui = 1 << TAG}},

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd)                                           \
    {                                                        \
        .v = (const char *[]) { "/bin/sh", "-c", cmd, NULL } \
    }

/* commands */
static char dmenumon[2] =
    "0"; /* component of dmenucmd, manipulated in spawn() */
static const char *dmenucmd[] = {"dmenu_run", "-fn", dmenufont, "-nb",
                                 col_gray1, "-nf", col_gray3, "-sb",
                                 col_cyan, "-sf", col_gray4, NULL};
static const char *termcmd[] = {"alacritty", NULL};
static const char *brighnessUp[] = {"brightnessctl", "s", "+5%", NULL};
static const char *brighnessDown[] = {"brightnessctl", "s", "5%-", NULL};
static const char *ranger[] = {"st", "-e", "ranger", NULL};

#include "movestack.c"

static const Key keys[] = {
    /* modifier                     key        function        argument */
    // brightness and audio
    {0,                             XF86XK_AudioLowerVolume, spawn, {.v = downvol}},
    {0,                             XF86XK_AudioMute, spawn, {.v = mutevol}},
    {0,                             XF86XK_AudioRaiseVolume, spawn, {.v = upvol}},
    {0,                             XK_Print, spawn, SHCMD("flameshot gui")},
    {0,                             XK_F10, spawn, {.v = brighnessDown}},
    {0,                             XK_F12, spawn, {.v = brighnessUp}},
    {MODKEY,                        XK_p, spawn, {.v = dmenucmd}},
    {MODKEY,                        XK_Return, spawn, {.v = termcmd}},
    {MODKEY|ShiftMask,              XK_Return, spawn, SHCMD("st")},
    {MODKEY,                        XK_b, togglebar, {0}},
    {MODKEY,                        XK_a, spawn, SHCMD("$HOME/.config/rofi/launchers/type-1/launcher.sh")},
    {MODKEY,                        XK_z, spawn, {.v = ranger}},
    {MODKEY,                        XK_v, spawn, SHCMD("clipcat-menu")},

    {MODKEY|ShiftMask,              XK_Left,      movestack,      {.i = +1 } },
	{MODKEY|ShiftMask,              XK_Right,      movestack,      {.i = -1 } },

    { MODKEY,                       XK_Left,      focusstackvis,  {.i = +1 } },
	{ MODKEY,                       XK_Right,      focusstackvis,  {.i = -1 } },
	{ MODKEY|ShiftMask,             XK_j,      focusstackhid,  {.i = +1 } },
	{ MODKEY|ShiftMask,             XK_k,      focusstackhid,  {.i = -1 } },

    {MODKEY,                        XK_i, incnmaster, {.i = +1}},
    {MODKEY,                        XK_d, incnmaster, {.i = -1}},
    {MODKEY,                        XK_h, setmfact, {.f = -0.05}},
    {MODKEY,                        XK_l, setmfact, {.f = +0.05}},
    {MODKEY|ControlMask, XK_Return, zoom, {0}},
    {MODKEY, XK_Tab, view, {0}},
    {MODKEY, XK_q, killclient, {0}},

    {MODKEY,                        XK_t, setlayout, {.v = &layouts[0]}},
    {MODKEY,                        XK_f, setlayout, {.v = &layouts[1]}},
    {MODKEY,                        XK_m, setlayout, {.v = &layouts[2]}},
    {MODKEY,                        XK_r, setlayout, {.v = &layouts[3]}},
    {MODKEY | ShiftMask,            XK_r, setlayout, {.v = &layouts[4]}},
    {MODKEY,                        XK_space, setlayout, {0}},
    {MODKEY | ShiftMask,            XK_space, togglefloating, {0}},
    {MODKEY | ShiftMask,            XK_f, togglefullscr, {0}},
    {MODKEY,                        XK_0, view, {.ui = ~0}},
    {MODKEY | ShiftMask,            XK_0, tag, {.ui = ~0}},
    {MODKEY,                        XK_comma, focusmon, {.i = -1}},
    {MODKEY,                        XK_period, focusmon, {.i = +1}},
    {MODKEY | ShiftMask,            XK_comma, tagmon, {.i = -1}},
    {MODKEY | ShiftMask,            XK_period, tagmon, {.i = +1}},

    { MODKEY,                       XK_s,      show,           {0} },
	{ MODKEY|ShiftMask,             XK_s,      showall,        {0} },
	{ MODKEY,                       XK_h,      hide,           {0} },

    {MODKEY,                        XK_n, togglealttag, {0}},
    {MODKEY,                        XK_minus, setgaps, {.i = -5}},
    {MODKEY,                        XK_equal, setgaps, {.i = +5}},
    {MODKEY | ShiftMask,            XK_minus, setgaps, {.i = GAP_RESET}},
    {MODKEY | ShiftMask,            XK_equal, setgaps, {.i = GAP_TOGGLE}},
    TAGKEYS(XK_1, 0) TAGKEYS(XK_2, 1) TAGKEYS(XK_3, 2) TAGKEYS(XK_4, 3)
        TAGKEYS(XK_5, 4) TAGKEYS(XK_6, 5) TAGKEYS(XK_7, 6) TAGKEYS(XK_8, 7)
            TAGKEYS(XK_9, 8)
    // {MODKEY | ShiftMask, XK_q, quit, {0}},
    {MODKEY | ShiftMask,            XK_q, spawn, SHCMD("~/.suckless/scripts/killdwm.sh")},
    {MODKEY | ControlMask | ShiftMask, XK_q, quit, {1}},
};

/* button definitions */
/* click can be ClkTagBar, ClkLtSymbol, ClkStatusText, ClkWinTitle,
 * ClkClientWin, or ClkRootWin */
static const Button buttons[] = {
    /* click                event mask      button          function argument */
    {ClkLtSymbol, 0, Button1, setlayout, {0}},
    {ClkLtSymbol, 0, Button3, setlayout, {.v = &layouts[2]}},
    {ClkWinTitle, 0, Button2, zoom, {0}},
    {ClkStatusText, 0, Button2, spawn, {.v = termcmd}},
    {ClkClientWin, MODKEY, Button1, movemouse, {0}},
    {ClkClientWin, MODKEY, Button2, togglefloating, {0}},
    {ClkClientWin, MODKEY, Button3, resizemouse, {0}},
    {ClkTagBar, 0, Button1, view, {0}},
    {ClkTagBar, 0, Button3, toggleview, {0}},
    {ClkTagBar, MODKEY, Button1, tag, {0}},
    {ClkTagBar, MODKEY, Button3, toggletag, {0}},
	{ClkWinTitle,          0,              Button1,        togglewin,      {0} },

};

