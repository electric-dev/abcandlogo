/*
 * turtle.h -- Public interface for the ABC turtle graphics extension
 *
 * Dissertation project: "ABC and Logo", 1993/94
 */

#ifndef TURTLE_H
#define TURTLE_H

/* Initialise the X11 graphics window (called automatically on first use) */
extern void turtle_init(void);

/* Command implementations */
extern Procedure b_FORWARD(int argc, value *argv);
extern Procedure b_BACK(int argc, value *argv);
extern Procedure b_RIGHT(int argc, value *argv);
extern Procedure b_LEFT(int argc, value *argv);
extern Procedure b_PENUP(int argc, value *argv);
extern Procedure b_PENDOWN(int argc, value *argv);
extern Procedure b_HOME(int argc, value *argv);
extern Procedure b_CLEARSCREEN(int argc, value *argv);
extern Procedure b_SETPOS(int argc, value *argv);
extern Procedure b_SETHEADING(int argc, value *argv);
extern Procedure b_HIDETURTLE(int argc, value *argv);
extern Procedure b_SHOWTURTLE(int argc, value *argv);

/* Registration table entry */
struct turtle_cmd {
    char      *name;       /* primary command name (UPPERCASE, Logo style) */
    char      *alias;      /* short alias, or NULL                         */
    Procedure (*func)(int, value *);
    int        nargs;
};

extern struct turtle_cmd turtle_cmds[];

#endif /* TURTLE_H */
