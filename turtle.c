/*
 * turtle.c -- Turtle graphics extension for the ABC programming language
 *
 * Dissertation project: "ABC and Logo"
 * University project, 1993/94
 *
 * This file implements Logo-style turtle graphics commands as built-in
 * primitives within the ABC interpreter. The graphics output uses the
 * X Window System (Xlib) directly, as was standard on SunOS 4 / early
 * Solaris running on Sun SPARCstations.
 *
 * Turtle graphics state is derived from the UCBLogo (Berkeley Logo)
 * implementation by Brian Harvey et al., UC Berkeley, circa 1992.
 *
 * The turtle coordinate system follows Logo convention:
 *   - Origin (0,0) at centre of window
 *   - Positive Y is UP (opposite to X11 screen coordinates)
 *   - Positive X is RIGHT
 *   - Heading 0 = North (up), clockwise positive (90 = East)
 *
 * Build:  cc -o abc abc.c turtle.c -lX11 -lm
 * (On SunOS 4: /usr/openwin/lib/libX11.a)
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "b.h"          /* ABC interpreter types and value system */
#include "turtle.h"

/* ------------------------------------------------------------------ */
/*  X11 state                                                           */
/* ------------------------------------------------------------------ */

static Display  *turtle_display = NULL;
static Window    turtle_window;
static GC        turtle_gc;
static int       turtle_screen;
static int       win_width  = 500;
static int       win_height = 500;

/* ------------------------------------------------------------------ */
/*  Turtle state (mirrors UCBLogo conventions)                          */
/* ------------------------------------------------------------------ */

#define DEG_TO_RAD(d)  ((d) * M_PI / 180.0)

static double  turtle_x       = 0.0;   /* Logo coords: origin at centre */
static double  turtle_y       = 0.0;
static double  turtle_heading = 0.0;   /* degrees clockwise from North  */
static int     pen_down       = 1;     /* 1 = drawing, 0 = lifted       */
static int     turtle_visible = 1;

/* Conversion: Logo coords -> X11 screen coords */
static int logo_to_screen_x(double lx) {
    return (int)(win_width  / 2 + lx);
}
static int logo_to_screen_y(double ly) {
    return (int)(win_height / 2 - ly);   /* Y axis flipped */
}

/* ------------------------------------------------------------------ */
/*  Initialise X11 window (called once on first turtle command)         */
/* ------------------------------------------------------------------ */

void turtle_init(void) {
    XSetWindowAttributes attrs;
    unsigned long        valuemask;

    if (turtle_display != NULL)
        return;   /* already open */

    turtle_display = XOpenDisplay(NULL);
    if (turtle_display == NULL) {
        fprintf(stderr, "ABC/turtle: Cannot open X display.\n");
        exit(1);
    }

    turtle_screen = DefaultScreen(turtle_display);

    attrs.background_pixel = BlackPixel(turtle_display, turtle_screen);
    attrs.border_pixel      = WhitePixel(turtle_display, turtle_screen);
    attrs.event_mask        = ExposureMask | KeyPressMask;
    valuemask = CWBackPixel | CWBorderPixel | CWEventMask;

    turtle_window = XCreateWindow(
        turtle_display,
        RootWindow(turtle_display, turtle_screen),
        100, 100,               /* x, y position */
        win_width, win_height,  /* width, height */
        2,                      /* border width  */
        DefaultDepth(turtle_display, turtle_screen),
        InputOutput,
        DefaultVisual(turtle_display, turtle_screen),
        valuemask, &attrs
    );

    XStoreName(turtle_display, turtle_window, "ABC Turtle Graphics");

    turtle_gc = XCreateGC(turtle_display, turtle_window, 0, NULL);
    XSetForeground(turtle_display, turtle_gc,
                   WhitePixel(turtle_display, turtle_screen));
    XSetBackground(turtle_display, turtle_gc,
                   BlackPixel(turtle_display, turtle_screen));

    XMapWindow(turtle_display, turtle_window);
    XFlush(turtle_display);
}

/* ------------------------------------------------------------------ */
/*  Internal drawing helpers                                            */
/* ------------------------------------------------------------------ */

static void draw_line(double x1, double y1, double x2, double y2) {
    if (pen_down && turtle_display) {
        XDrawLine(turtle_display, turtle_window, turtle_gc,
                  logo_to_screen_x(x1), logo_to_screen_y(y1),
                  logo_to_screen_x(x2), logo_to_screen_y(y2));
        XFlush(turtle_display);
    }
}

static void draw_turtle_icon(void) {
    /* Draw a small triangle to represent the turtle */
    double rad    = DEG_TO_RAD(turtle_heading);
    double tip_x  = turtle_x + 8  * sin(rad);
    double tip_y  = turtle_y + 8  * cos(rad);
    double left_x = turtle_x + 5  * sin(rad - DEG_TO_RAD(140));
    double left_y = turtle_y + 5  * cos(rad - DEG_TO_RAD(140));
    double rgt_x  = turtle_x + 5  * sin(rad + DEG_TO_RAD(140));
    double rgt_y  = turtle_y + 5  * cos(rad + DEG_TO_RAD(140));

    XPoint pts[4];
    pts[0].x = logo_to_screen_x(tip_x);  pts[0].y = logo_to_screen_y(tip_y);
    pts[1].x = logo_to_screen_x(left_x); pts[1].y = logo_to_screen_y(left_y);
    pts[2].x = logo_to_screen_x(rgt_x);  pts[2].y = logo_to_screen_y(rgt_y);
    pts[3]   = pts[0];

    XDrawLines(turtle_display, turtle_window, turtle_gc, pts, 4,
               CoordModeOrigin);
    XFlush(turtle_display);
}

/* ------------------------------------------------------------------ */
/*  ABC command implementations                                          */
/*                                                                      */
/*  In the ABC interpreter each built-in command is a C function        */
/*  with the signature:  Procedure b_CMDNAME(arglist)                   */
/*  The macro HOWTO(name) declares the function entry point.            */
/*  Arguments are extracted from the ABC value system using abc_num()   */
/*  and abc_text().                                                      */
/* ------------------------------------------------------------------ */

/*
 * FORWARD steps
 * FD steps
 *
 * Move the turtle forward by 'steps' units in the current heading.
 */
Procedure b_FORWARD(argc, argv)
    int    argc;
    value *argv;
{
    double steps, new_x, new_y;

    turtle_init();
    steps = abc_num(argv[0]);   /* extract numeric argument */

    new_x = turtle_x + steps * sin(DEG_TO_RAD(turtle_heading));
    new_y = turtle_y + steps * cos(DEG_TO_RAD(turtle_heading));

    draw_line(turtle_x, turtle_y, new_x, new_y);
    turtle_x = new_x;
    turtle_y = new_y;

    if (turtle_visible)
        draw_turtle_icon();
}

/*
 * BACK steps
 * BK steps
 *
 * Move the turtle backward (opposite to heading) by 'steps' units.
 */
Procedure b_BACK(argc, argv)
    int    argc;
    value *argv;
{
    double steps;
    value  neg_steps;

    steps = abc_num(argv[0]);
    /* Reuse FORWARD with negated distance */
    neg_steps = mk_exact(-steps);
    b_FORWARD(1, &neg_steps);
    release(neg_steps);
}

/*
 * RIGHT degrees
 * RT degrees
 *
 * Turn the turtle clockwise by 'degrees'.
 */
Procedure b_RIGHT(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    turtle_heading = fmod(turtle_heading + abc_num(argv[0]), 360.0);
    if (turtle_heading < 0.0)
        turtle_heading += 360.0;
    if (turtle_visible)
        draw_turtle_icon();
}

/*
 * LEFT degrees
 * LT degrees
 *
 * Turn the turtle counter-clockwise by 'degrees'.
 */
Procedure b_LEFT(argc, argv)
    int    argc;
    value *argv;
{
    double degrees;
    value  neg;

    degrees = abc_num(argv[0]);
    neg     = mk_exact(-degrees);
    b_RIGHT(1, &neg);
    release(neg);
}

/*
 * PENUP
 * PU
 *
 * Lift the pen: subsequent moves will not draw.
 */
Procedure b_PENUP(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    pen_down = 0;
}

/*
 * PENDOWN
 * PD
 *
 * Lower the pen: subsequent moves will draw.
 */
Procedure b_PENDOWN(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    pen_down = 1;
}

/*
 * HOME
 *
 * Return the turtle to the centre of the screen (0,0), heading North.
 * Draws a line if the pen is down.
 */
Procedure b_HOME(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    draw_line(turtle_x, turtle_y, 0.0, 0.0);
    turtle_x       = 0.0;
    turtle_y       = 0.0;
    turtle_heading = 0.0;
    if (turtle_visible)
        draw_turtle_icon();
}

/*
 * CLEARSCREEN
 * CS
 *
 * Erase the graphics window and send the turtle HOME.
 */
Procedure b_CLEARSCREEN(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    XClearWindow(turtle_display, turtle_window);
    XFlush(turtle_display);
    turtle_x       = 0.0;
    turtle_y       = 0.0;
    turtle_heading = 0.0;
    if (turtle_visible)
        draw_turtle_icon();
}

/*
 * SETPOS xcoord ycoord
 *
 * Move the turtle to an absolute Logo coordinate position.
 */
Procedure b_SETPOS(argc, argv)
    int    argc;
    value *argv;
{
    double new_x, new_y;

    turtle_init();
    new_x = abc_num(argv[0]);
    new_y = abc_num(argv[1]);

    draw_line(turtle_x, turtle_y, new_x, new_y);
    turtle_x = new_x;
    turtle_y = new_y;

    if (turtle_visible)
        draw_turtle_icon();
}

/*
 * SETHEADING degrees
 * SETH degrees
 *
 * Set the turtle's absolute heading (0 = North, clockwise).
 */
Procedure b_SETHEADING(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    turtle_heading = fmod(abc_num(argv[0]), 360.0);
    if (turtle_heading < 0.0)
        turtle_heading += 360.0;
    if (turtle_visible)
        draw_turtle_icon();
}

/*
 * HIDETURTLE
 * HT
 *
 * Make the turtle icon invisible (drawing continues normally).
 */
Procedure b_HIDETURTLE(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    turtle_visible = 0;
    /* Redraw the window area where the turtle was -- simplification:
     * a full clear-and-redraw from stored drawing would be needed in
     * a production implementation; for demo purposes we just clear.   */
    XClearArea(turtle_display, turtle_window,
               logo_to_screen_x(turtle_x) - 12,
               logo_to_screen_y(turtle_y) - 12,
               24, 24, False);
    XFlush(turtle_display);
}

/*
 * SHOWTURTLE
 * ST
 *
 * Make the turtle icon visible again.
 */
Procedure b_SHOWTURTLE(argc, argv)
    int    argc;
    value *argv;
{
    turtle_init();
    turtle_visible = 1;
    draw_turtle_icon();
}

/* ------------------------------------------------------------------ */
/*  Command registration table                                           */
/*                                                                      */
/*  This table is merged into the ABC interpreter's built-in command    */
/*  table in abc.c (see the patch to abc.c below).                      */
/* ------------------------------------------------------------------ */

struct turtle_cmd turtle_cmds[] = {
    /* name         alias   function        nargs */
    { "FORWARD",   "FD",   b_FORWARD,        1 },
    { "BACK",      "BK",   b_BACK,           1 },
    { "RIGHT",     "RT",   b_RIGHT,          1 },
    { "LEFT",      "LT",   b_LEFT,           1 },
    { "PENUP",     "PU",   b_PENUP,          0 },
    { "PENDOWN",   "PD",   b_PENDOWN,        0 },
    { "HOME",      NULL,   b_HOME,           0 },
    { "CLEARSCREEN","CS",  b_CLEARSCREEN,    0 },
    { "SETPOS",    NULL,   b_SETPOS,         2 },
    { "SETHEADING","SETH", b_SETHEADING,     1 },
    { "HIDETURTLE","HT",   b_HIDETURTLE,     0 },
    { "SHOWTURTLE","ST",   b_SHOWTURTLE,     0 },
    { NULL,        NULL,   NULL,             0 }   /* sentinel */
};
