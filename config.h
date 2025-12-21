#ifndef CALENDAR_CONFIG_H
#define CALENDAR_CONFIG_H
#include "calendar.h"
#include <ncurses.h>

#define PAIR_SELECTED       1
#define PAIR_HIGHLIGHT      2
#define PAIR_ERROR          3


#define FG_SELECTED       COLOR_BLACK
#define BG_SELECTED       COLOR_YELLOW

#define FG_HIGHLIGHT      COLOR_YELLOW
#define BG_HIGHLIGHT      COLOR_BLACK

#define FG_ERROR          COLOR_RED
#define BG_ERROR          COLOR_BLACK

// #define SH(c)      ("sh", "-c", c, (char*)NULL)



struct keybind keybinds[] = {
		{ .key = 'j', 		.action=action_selection_down,		            .when=NULL,			.help_msg = "[%c] Goes down in the selection menu",},
		{ .key = 'k', 		.action=action_selection_up,		            .when=NULL,			.help_msg = "[%c] Goes up in the selection menu",},
		{ .key = 'J', 		.action=action_move_selected_down,		            .when=NULL,			.help_msg = "[%c] Moves up the selected entry in the selection menu",},
		{ .key = 'K', 		.action=action_move_selected_up,		            .when=NULL,			.help_msg = "[%c] Moves down the selected entry in the selection menu",},
		{ .key = '+', 		.action=action_add_entry,		                .when=NULL,			.help_msg = "[%c] Adds a new entry",},
		{ .key = 's', 		.action=action_save,		                    .when=NULL,			.help_msg = "[%c] Save",},
		{ .key = 'l', 		.action=action_load,		                    .when=NULL,			.help_msg = "[%c] Load",},
		// { .key = 'x', 		.action=action_highlight,		                .when=NULL,			.help_msg = "[%c] Highlights current",},
		// { .key = 'X', 		.action=action_unhighlight,		                .when=NULL,			.help_msg = "[%c] Unhighlights current",},
		// { .key = '*', 		.action=action_unhighlight_all,		            .when=NULL,			.help_msg = "[%c] Unhighlights all",},
		// { .key = 'd', 		.action=action_add_entry_date,		            .when=NULL,			.help_msg = "[%c] Adds the entry date if not present",},
		{ .key = 'c', 		.action=action_add_entry_command,		        .when=NULL,			.help_msg = "[%c] Adds the entry command",},
		{ .key = KEY_DC,    .action=action_delete_entry,		            .when=NULL,			.help_msg = "[%c] Delets selected entry",},
		{ .key = 't', 		.action=action_add_entry_time,		            .when=NULL,			.help_msg = "[%c] Adds the entry time if not present",},
		{ .key = 'T', 		.action=action_remove_entry_time,		            .when=NULL,			.help_msg = "[%c] Removes the entry time if present",},
		{ .key = 'm', 		.action=action_modify_entry_description,		.when=NULL,			.help_msg = "[%c] Modifies entry description",},
		{ .key = 'M', 		.action=action_modify_entry_date,		        .when=NULL,			.help_msg = "[%c] Modifies entry date if present and adds it if not present",},
		{ .key = 'q', 		.action=action_quit,		                    .when=NULL,			.help_msg = "[%c] Quit",},
		{ .key = '?', 		.action=action_show_helpmsg,		            .when=NULL,			.help_msg = "[%c] Show this page",},
};

int priority_attrs[] = {
       A_NORMAL,
       A_UNDERLINE,
       A_BOLD,
       A_STANDOUT
};


#endif //  FRACTAL_CONFIG_H
