#ifndef CALENDAR_H
#define CALENDAR_H
#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <stdlib.h>
#define VEC_SIZE(a) (a ? sizeof(a)/sizeof(*a) : 0)

#ifndef LOGFILE_NAME
#define LOGFILE_NAME "/home/ganon/.local/share/calendar/calendar.log"
//#define LOGFILE_NAME "calendar.log"
#endif

/* macros took from tsoding/nob.h */


#define NOB_DA_INIT_CAP 256
#define nob_da_reserve(da, expected_capacity)                                              \
    do {                                                                                   \
        if ((expected_capacity) > (da)->capacity) {                                        \
            if ((da)->capacity == 0) {                                                     \
                (da)->capacity = NOB_DA_INIT_CAP;                                          \
            }                                                                              \
            while ((expected_capacity) > (da)->capacity) {                                 \
                (da)->capacity *= 2;                                                       \
            }                                                                              \
            (da)->items = realloc((da)->items, (da)->capacity * sizeof(*(da)->items)); \
            assert((da)->items != NULL && "Memory error: RAM not sufficent.");             \
        }                                                                                  \
    } while (0)

// Append an item to a dynamic array
#define nob_da_append(da, item)                \
    do {                                       \
        nob_da_reserve((da), (da)->count + 1); \
        (da)->items[(da)->count++] = (item);   \
    } while (0)

#define nob_da_free(da) NOB_FREE((da).items)

#define nob_da_resize(da, new_size)     \
    do {                                \
        nob_da_reserve((da), new_size); \
        (da)->count = (new_size);       \
    } while (0)

/* end of code took ;) */

typedef struct calendar_entry {
      struct tm duedate;
      struct tm created_on;
      struct tm modified_on;
      char description[128];
      char due_command[512];
      bool is_due_date;
      bool is_date_time;
      bool is_due_command;
      int priority;
} calendar_entry;


struct sstate {
		int height;
		int width;
        struct {
               bool entries;
               bool selection;
               bool highlight;
        } modifications; // since last window write, only for display

        struct s_entries{
               calendar_entry* items;
               size_t count;
               size_t capacity;
        } entries;

        struct {
               size_t* items;
               size_t count;
               size_t capacity;
        } highlighted;

        size_t entry_selected_index;
		FILE* log;
};




struct keybind {
		int key;
		bool (*action)(struct sstate* pstate);      // returns if the succesfulness of the action
		bool (*when)(struct sstate state, int key); // CAN BE NULL(it means that it will be all the time)
		const char* help_msg;
};






extern int init(struct sstate* pstate);
extern int mainloop(struct sstate* pstate);
extern int main(int argc, char** argv);
extern int finish(struct sstate* pstate);

// NOT IMPLEMENTED YET
//extern bool is_shift([[maybe_unused]] struct sstate* pstate);
//extern bool is_control([[maybe_unused]] struct sstate* pstate);
extern void exec_due(const char* timer_path, long long secs);
extern bool modify_entry_date(struct sstate* pstate, bool add, bool add_time); 
extern bool load(struct sstate* pstate, FILE* stream, const char* filename); 
extern bool save(struct sstate* pstate, FILE* stream, const char* filename); 

/* actions */
extern bool action_set_due_command         ([[maybe_unused]] struct sstate* pstate); 
extern bool action_selection_down          ([[maybe_unused]] struct sstate* pstate); 
extern bool action_selection_up            ([[maybe_unused]] struct sstate* pstate); 
extern bool action_move_selected_up        ([[maybe_unused]] struct sstate* pstate); 
extern bool action_move_selected_down      ([[maybe_unused]] struct sstate* pstate); 

extern bool action_add_entry               ([[maybe_unused]] struct sstate* pstate); 
extern bool action_add_entry_date          ([[maybe_unused]] struct sstate* pstate);
extern bool action_add_entry_time          ([[maybe_unused]] struct sstate* pstate);
extern bool action_remove_entry_time          ([[maybe_unused]] struct sstate* pstate);
extern bool action_add_entry_command       ([[maybe_unused]] struct sstate* pstate);
extern bool action_modify_entry_description([[maybe_unused]] struct sstate* pstate); 
extern bool action_modify_entry_date       ([[maybe_unused]] struct sstate* pstate); 
extern bool action_delete_entry            ([[maybe_unused]] struct sstate* pstate);

extern bool action_load                    ([[maybe_unused]] struct sstate* pstate); 
extern bool action_save                    ([[maybe_unused]] struct sstate* pstate); 
extern bool action_highlight               ([[maybe_unused]] struct sstate* pstate); 
extern bool action_unhighlight             ([[maybe_unused]] struct sstate* pstate);
extern bool action_unhighlight_all         ([[maybe_unused]] struct sstate* pstate);
extern bool action_quit                    ([[maybe_unused]] struct sstate* pstate); 
extern bool action_show_helpmsg            ([[maybe_unused]] struct sstate* pstate); // pstate unused


extern void visualize(struct sstate* pstate); 

extern const char* help_message_header;
extern struct keybind keybinds[];
extern int priority_attrs[];
extern size_t maxlen;
extern size_t keybinds_n;


#endif // CALENDAR_H
