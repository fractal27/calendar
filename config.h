#ifndef CALENDAR_CONFIG_H
#define CALENDAR_CONFIG_H
#include "calendar.h"
#include <ncurses.h>

struct keybind keybinds[] = {
		{ .key = 'j', 		.action=action_selection_down,		            .when=NULL,			.help_msg = "[%c] Goes down in the selection menu",},
		{ .key = 'k', 		.action=action_selection_up,		            .when=NULL,			.help_msg = "[%c] Goes up in the selection menu",},
		{ .key = '+', 		.action=action_add_entry,		                .when=NULL,			.help_msg = "[%c] add entry",},
		{ .key = 's', 		.action=action_save,		                    .when=NULL,			.help_msg = "[%c] Save",},
		{ .key = 'l', 		.action=action_load,		                    .when=NULL,			.help_msg = "[%c] Load",},
		{ .key = 'm', 		.action=action_modify_entry_description,		.when=NULL,			.help_msg = "[%c] Load",},
		{ .key = 'M', 		.action=action_modify_entry_date,		        .when=NULL,			.help_msg = "[%c] Load",},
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
