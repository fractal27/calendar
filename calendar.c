// #include "calendar.h" 
// later
#define _XOPEN_SOURCE 700

#include <assert.h>
#include <time.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <ncurses.h>
#include <errno.h>
#include <locale.h>
#include <unistd.h>
#include "calendar.h"
#include "config.h"

#define STRLEN_DATE_STRING      (2+1+2+1+4)
#define STRLEN_TIME_STRING      (2+1+2+1+2)
#define BUFF_SIZE               100

#define max(a, b)  ((a > b)? a: b)
#define min(a, b)  ((a < b)? a: b)

const char* top_bar_message = "CLI Calendar v0.6";
const char* help_message_header = "HELP";
char filename_save_buffer[BUFF_SIZE];
size_t keybinds_n;
size_t maxlen = 0;

int 
init(struct sstate* pstate) {
       struct sstate state = {};
       *pstate = state;

       FILE* fp = fopen(LOGFILE_NAME, "w");

       initscr();
       start_color();

       init_pair(PAIR_SELECTED,  FG_SELECTED,  BG_SELECTED);
       init_pair(PAIR_HIGHLIGHT, FG_HIGHLIGHT, BG_HIGHLIGHT);
       init_pair(PAIR_ERROR,     FG_ERROR,     BG_ERROR);

       setlocale(LC_ALL, "");
       curs_set(0);
       cbreak();
       noecho();
       clear();
       keypad(stdscr, TRUE);
       size_t i = sizeof(keybinds)/sizeof(struct keybind);
       size_t str_len;
       keybinds_n = i;
       assert(i > 0 && "help messages/ not present");
       while(i--){
              if((str_len = strlen(keybinds[i].help_msg)) > maxlen) 
                     maxlen = str_len;
       };
       maxlen+=2;
       pstate->log = fp ? fp : stderr;

       return EXIT_SUCCESS;
}

int
clamp(int v, int min, int max){
       if(v < min) return min;
       if(v > max) return max;
       return v;
}

void
display_comment(struct sstate* pstate, int color_pair, const char* fmt,...){
       char buf[BUFF_SIZE];
       va_list args;
       va_start(args, fmt);
       vsprintf(buf, fmt, args);
       mvprintw(pstate->height-1, 1, "[%s]",buf);
       refresh();
}







bool 
action_move_selected_down([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: move_selected_down");
       if(pstate->entry_selected_index >= pstate->entries.count - 1)
              return false;

       struct calendar_entry tmp = pstate->entries.items[pstate->entry_selected_index];
       pstate->entries.items[pstate->entry_selected_index] = pstate->entries.items[pstate->entry_selected_index+1];
       pstate->entries.items[pstate->entry_selected_index+1] = tmp;
       pstate->modifications.selection = true;
       action_selection_down(pstate);
       return true;
}

bool 
action_selection_down([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: selection_down");
       if(pstate->entry_selected_index < pstate->entries.count-1) {
              pstate->entry_selected_index++;
       }
       mvprintw(0, 3, "[down]");
       refresh();
       return true;
}


void
exec_due(const char* timer_path, long long secs){
       if(!fork()){
               sleep(secs);
               execlp("mpv","mpv", timer_path, (char *)NULL);
               mvprintw(0,1, "mpv: `mpv '%s' %lld`: %s", timer_path, secs, strerror(errno));
               exit(1);
       }
}

bool 
action_move_selected_up([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: move_selected_up");
       struct calendar_entry tmp = pstate->entries.items[pstate->entry_selected_index];
       pstate->entries.items[pstate->entry_selected_index] = pstate->entries.items[pstate->entry_selected_index-1];
       pstate->entries.items[pstate->entry_selected_index-1] = tmp;
       action_selection_up(pstate);
       return true;
}

bool 
action_selection_up([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: selection_up");
       if(pstate->entry_selected_index > 0) {
              pstate->entry_selected_index--;
       } else return false;
       mvprintw(0, 3, "[up]");
       refresh();
       return true;
}

bool 
action_highlight([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: highlight");
       bool present = false;

       for(int i = 0; i < pstate->highlighted.count; i++){
              if(pstate->highlighted.items[i] == pstate->entry_selected_index){
                     present = true;
                     break;
              }
       }

       if(!present){
              nob_da_append(&pstate->highlighted, pstate->entry_selected_index);
              pstate->modifications.highlight = true;
       }
       return !present;
}
bool 
action_unhighlight([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: unhighlight");
       bool present = false;

       for(int i = 0; i < pstate->highlighted.count; i++){
              if(pstate->highlighted.items[i] == pstate->entry_selected_index){
                     present = true;
                     if(i != pstate->highlighted.count - 1)
                            memmove(&pstate->highlighted.items[i],&pstate->highlighted.items[i+1],sizeof(size_t));
                     pstate->highlighted.count--;
                     pstate->modifications.highlight = true;
                     break;
              }
       }

       return present;
}

bool 
action_unhighlight_all([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: unhighlight_all");
       nob_da_resize(&pstate->highlighted,0);
       pstate->modifications.highlight = true;
       return true;
}

bool
action_modify_entry_description([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: modify_entry_description");
       if(!pstate->entries.count)
        return false;
       char buffer[BUFF_SIZE];
       size_t description_len = strlen(pstate->entries.items[pstate->entry_selected_index].description);
       size_t i = 0;
       int ch;
       
       // erase characters
       for(int j = 0; j < description_len; j++)
              mvaddch(pstate->entry_selected_index+1, 3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+j, ' ');

       
       curs_set(1);
       mvinch(pstate->entry_selected_index+1, 3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+i);
       attron(COLOR_PAIR(PAIR_HIGHLIGHT));
       while ((ch = wgetch(stdscr)) != '\n' && i < BUFF_SIZE - 1) {
              if (ch == KEY_MOUSE) continue;
              else if ((ch == KEY_BACKSPACE || ch == 127 || ch == 8) && i > 0) {
                     // Handle backspace
                     i--;
                     buffer[i] = '\0';

                     // Erase character on screen
                     attroff(COLOR_PAIR(PAIR_HIGHLIGHT));
                     mvaddch(pstate->entry_selected_index+1, 3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+i, ' ');
                     attron(COLOR_PAIR(PAIR_HIGHLIGHT));
                     move(pstate->entry_selected_index+1, 3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+i);
                     refresh();
              } else if (ch >= 32 && ch <= 126) {  // Printable ASCII range
                     buffer[i] = ch;
                     mvaddch(pstate->entry_selected_index+1, 3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING + i+1, ch);
                     refresh();
                     i++;
              }
       }
       attroff(COLOR_PAIR(PAIR_HIGHLIGHT));
       buffer[i] = '\0';
       strncpy(pstate->entries.items[pstate->entry_selected_index].description,
                     buffer, strlen(buffer)+1);
       pstate->entries.items[pstate->entry_selected_index].modified_on = *localtime(&(time_t){time(NULL)});
       pstate->modifications.entries = true;
       return 1;
}

bool
modify_entry_date(struct sstate* pstate, bool add, bool add_time){
       if(!pstate->entries.count)
              return false;

       struct calendar_entry current = pstate->entries.items[pstate->entry_selected_index];
       struct calendar_entry*reference_to_current = &pstate->entries.items[pstate->entry_selected_index];
       struct tm tm_duedate, now;

       size_t description_len = strlen(current.description);
       size_t i = 0;
       const size_t time_string_size = STRLEN_DATE_STRING + 1 + (current.is_date_time || add_time
                                                  ? STRLEN_TIME_STRING
                                                  : 0 ) + 1;
       size_t selected_index = pstate->entry_selected_index;
       int ch, next_character;
       char buffer[time_string_size];
       char time_buff[time_string_size];
       const char* time_format_string_for_input, *time_format_string_for_generation;

       // add parameter used incorrectly
       if(add && current.is_due_date)       return false;
       if(add_time && current.is_date_time) return false;


       if(add) reference_to_current->is_due_date = true;
       else if(!current.is_due_date)
              return false;
       if(current.is_date_time){
              time_format_string_for_generation = "%d/%m/%Y %H:%M:%S";
              time_format_string_for_input = "%d/%m/%Y %H:%M:%S";
       } else {
              if(add_time){
                     reference_to_current->is_date_time = true;
                     time_format_string_for_generation = "%d/%m/%Y";
                     time_format_string_for_input = "%d/%m/%Y %H:%M:%S";
              } else {
                     time_format_string_for_generation = "%d/%m/%Y";
                     time_format_string_for_input = "%d/%m/%Y";
              }
       }


       if(add){
              if(!add_time){
                     strncpy(time_buff, "00/00/0000", STRLEN_DATE_STRING); 
              } else { 
                     strncpy(time_buff, "00/00/0000 00:00:00", STRLEN_DATE_STRING+1+STRLEN_TIME_STRING);
              }
       } else if(!strftime(time_buff, time_string_size, time_format_string_for_generation, &current.duedate)){
              attron(COLOR_PAIR(PAIR_ERROR));
              mvprintw(0, 0, "strftime error'd to create `struct tm` for buffer `%s` with format `%s`", time_buff, time_format_string_for_input);
              attroff(COLOR_PAIR(PAIR_ERROR));
              if(add_time) reference_to_current->is_date_time = false;
              return false;
       }

       if(!add && add_time) {
              strncat(time_buff, " 00:00:00", 1+STRLEN_TIME_STRING+1);
       } 

       if(add){
              mvprintw(selected_index+1, 3, "%s", time_buff);
       } else if(add_time){ //only add time
              i = STRLEN_DATE_STRING+1;
              strncpy(buffer, time_buff, strlen(time_buff));
              mvprintw(selected_index+1, 3+i, "00:00:00");
       }
       curs_set(1);
       mvinch(selected_index+1, 3+i);
       attron(COLOR_PAIR(PAIR_HIGHLIGHT));
       while ((ch = wgetch(stdscr)) != '\n' && i < time_string_size-1) {
              bool is_mouse = (ch == KEY_MOUSE);
              bool is_backspace = (ch == KEY_BACKSPACE || ch == 127 || ch == 8);
              bool is_digit = (ch >= '0' && ch <= '9');
              
              //number of highlighted items(defaults to 1)
              size_t highlight_count = pstate->highlighted.count ? pstate->highlighted.count : 1;

              for(size_t hl_index = 0; hl_index < highlight_count; hl_index++) {
                     if(pstate->highlighted.count){
                            selected_index = pstate->highlighted.items[hl_index];
                     } 

                     if (is_mouse){
                            break;
                     } else if (is_backspace) {
                            // Erase character on screen
                            refresh();
                            attroff(COLOR_PAIR(PAIR_HIGHLIGHT));
                            mvaddch(selected_index+1, 3+i-1, time_buff[i-1]);
                            attron(COLOR_PAIR(PAIR_HIGHLIGHT));
                            move(selected_index+1, 3 + i-1);
                            refresh();
                     } else if (is_digit) {
                            mvaddch(selected_index + 1, 3 + i, ch);
                            refresh();
                     }
              }

              if (is_backspace) {
                     i--;
                     buffer[i] = time_buff[i];
              } else if(is_digit){
                     buffer[i] = ch;
                     next_character = mvinch((pstate->highlighted.count?pstate->highlighted.items[0]:selected_index)+ 1, 3 + i + 1 );

                     if((char)next_character == '/'
                                   || (char)next_character == ' '
                                   || (char)next_character == ':'){
                            if(i + 1 < BUFF_SIZE - 2){
                                   i++;
                                   buffer[i] = (char)next_character;
                            }
                     }
              }
              i++;
       }
       refresh();
       attroff(COLOR_PAIR(PAIR_HIGHLIGHT));
       while(i < time_string_size-1){
              buffer[i] = time_buff[i];
              i++;
       }

       buffer[i] = '\0';

       if(strptime(buffer, time_format_string_for_input, &tm_duedate) == NULL){
              attron(COLOR_PAIR(PAIR_HIGHLIGHT));
              mvprintw(0, 0, "Error: Time buffer `%s` not compliant with format",buffer);
              attroff(COLOR_PAIR(PAIR_HIGHLIGHT));
              if(add)      reference_to_current->is_due_date = false;
              if(add_time) reference_to_current->is_date_time= false;
              return false;
       }
       now = *localtime(&(time_t){time(NULL)});
       if(pstate->highlighted.count){
              for(int i = 0; i < pstate->highlighted.count; i++){
                     pstate->entries.items[i].duedate = tm_duedate;
                     pstate->entries.items[i].modified_on = now;
              }
       } else pstate->entries.items[pstate->entry_selected_index].duedate = tm_duedate;

       pstate->entries.items[pstate->entry_selected_index].modified_on = now;
       pstate->modifications.entries = true;

       return true;
}

bool
action_add_entry_date([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: add_entry_date");
       return modify_entry_date(pstate, true, false);
}

bool action_delete_entry([[maybe_unused]] struct sstate* pstate){
       // display_comment(pstate, 1, "action: delete_entry");

       size_t i = pstate->entry_selected_index;
       if(!pstate->entries.count)
              return false;

       calendar_entry* entry_sel = &pstate->entries.items[i];
       size_t idx;
       if(i < pstate->entries.count - 1)
       {
              // basically memmove, but memmove doesn't work because
              // of overlap(I think) @TMPSOL
              for(idx = 0;idx < pstate->entries.count-i;idx++){
                     pstate->entries.items[i+idx]=pstate->entries.items[i+idx+1];
              }
       } else if(pstate->entries.count != 1){
              pstate->entry_selected_index--;
       }
       pstate->entries.count--;
       pstate->modifications.selection = true;
       return true;
}

bool
action_add_entry_time([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: add_entry_time");
       return modify_entry_date(pstate, false, true);
}

bool
action_remove_entry_time([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: remove_entry_time");
       if(pstate->entries.count && pstate->entry_selected_index > 0
       && pstate->entry_selected_index < pstate->entries.count){
              pstate->entries.items[pstate->entry_selected_index].is_date_time = false;
              pstate->modifications.selection = true;
              return true;
       }
       return false;
}

bool
action_modify_entry_date([[maybe_unused]] struct sstate* pstate){
       display_comment(pstate, 1, "action: modify_entry_date");
       bool create_date = !pstate->entries.items[pstate->entry_selected_index].is_due_date;

       return modify_entry_date(pstate, create_date, false);
}

void tui_init(WINDOW* entrywin, int entry_width, uint32_t* pwindow_width, uint32_t mainwindow_width,
              const char* entry_title, uint32_t* pwindow_start_x, bool onlyvars){
       // assert(pwindow_width != NULL);
       if(!onlyvars){
              wclear(entrywin);
              box(entrywin, 0, 0);
       }
       *pwindow_width = (uint32_t)clamp((int)entry_width, 0, (int)mainwindow_width-2);
       *pwindow_start_x = (mainwindow_width-*pwindow_width)/2;
       if(!onlyvars){
              mvwprintw(entrywin, 0, (*pwindow_width-strlen(entry_title)+1)/2, "%s", entry_title);
              wrefresh(entrywin);
       }
}

bool
tui_entry(const char* entry_title, 
              uint32_t mainwindow_height, uint32_t mainwindow_width,
              uint32_t entry_width, char entry_buffer[], size_t bufsize){
       WINDOW* entrywin;
       char buffer[bufsize];
       uint32_t window_width;
       uint32_t window_start_x;

       int prevheight = -1, prevwidth = -1;
       size_t i = 0;
       bool erased = false;
       int ch;

       curs_set(1);
       //initialize only the variables

       tui_init(entrywin, entry_width, &window_width,
                    mainwindow_width, entry_title, &window_start_x, true);
       entrywin = newwin(1 + 2, window_width, (mainwindow_height - 3) / 2, window_start_x);
       
       //initialize the rest
       tui_init(entrywin, entry_width, &window_width,
                    mainwindow_width, entry_title, &window_start_x, false);
       mvwinch(entrywin, 1, 1);

       while ((ch = wgetch(entrywin)) != '\n' && i < BUFF_SIZE - 1) {
              getmaxyx(stdscr, mainwindow_width, mainwindow_height);
              if(prevheight != mainwindow_height || prevwidth != mainwindow_width){
                     tui_init(entrywin,entry_width, &window_width,
                                  mainwindow_width, entry_title, &window_start_x, false);
                     clear();
                     wrefresh(entrywin);
              }
              prevheight = mainwindow_height;
              prevwidth = mainwindow_width;

              if (ch == KEY_MOUSE) continue;
              else if ((ch == KEY_BACKSPACE || ch == 127 || ch == 8) && i > 0) {
                     // Handle backspace
                     i--;
                     buffer[i] = '\0';

                     // Erase character on screen
                     mvwaddch(entrywin, 1, 1 + i, ' ');
                     wmove(entrywin, 1, 1 + i);
                     //wrefresh(entrywin);
                     erased = true;
              } else if (ch >= 32 && ch <= 126) {  // Printable ASCII range
                     buffer[i] = ch;
                     buffer[i+1] = '\0';

                     if(i > mainwindow_width - 2){
                            mvwprintw(entrywin, 1, 1, "%s", &buffer[i-window_width+1]);
                     }

                     mvwaddch(entrywin, 1, 1 + i, ch);
                     //wrefresh(entrywin);
                     i++;
              } else {
                     // maybe ? 
                     return false;
              }
       }
       buffer[i] = '\0';
       wclear(entrywin);
       delwin(entrywin);
       strncpy(entry_buffer,buffer,bufsize);
       return true;
}

bool
load(struct sstate* pstate, FILE* file, const char* filename)
{
       fread(&pstate->entries.count,sizeof(size_t),1,file);
       nob_da_reserve(&pstate->entries,pstate->entries.count);
       if(fread(pstate->entries.items,sizeof(struct calendar_entry),pstate->entries.count,file)){
              strncpy(filename_save_buffer,filename,BUFF_SIZE-1);
              pstate->modifications.entries = true;
              return true;
       }
       return false;
}
bool
save(struct sstate* pstate, FILE* file, const char* filename){
       fwrite(&pstate->entries.count,sizeof(size_t),1,file);
       if(fwrite(pstate->entries.items,sizeof(*pstate->entries.items)*pstate->entries.count,pstate->entries.count,file)){
              fflush(file);
              if(filename_save_buffer != filename)
                     memmove(filename_save_buffer,filename,BUFF_SIZE);
              return true;
       }
       return false;
}

bool 
action_load([[maybe_unused]] struct sstate* pstate)
{
#define FILENAME_BUFSIZE 256
       display_comment(pstate, 1, "action: load");
       char load_filename[FILENAME_BUFSIZE];
       const size_t load_filename_sizeof = FILENAME_BUFSIZE;

       tui_entry("Load in path:", pstate->height, pstate->width, 100, load_filename, FILENAME_BUFSIZE);
       FILE* file = fopen(load_filename,"r");

       if(file){
              load(pstate,file, load_filename);
              fclose(file);
              refresh();
              return true;
       } else {
              mvprintw(0,0, "Couldn't load file `%s`, because of `%s`", load_filename, strerror(errno));
              refresh();
              return false;
       }
#undef FILENAME_BUFSIZE
}
bool 
action_save([[maybe_unused]] struct sstate* pstate)
{
#define SAVE_BUFFER_PATH_SIZE  BUFF_SIZE
       display_comment(pstate, 1, "action: save");
       char save_buffer_path[SAVE_BUFFER_PATH_SIZE];
       char* save_filename;
       bool save_ret;
       if(*filename_save_buffer != '\0')
              save_filename = &filename_save_buffer[0];
       else {
              tui_entry("Save in path:", pstate->height, pstate->width, 100, save_buffer_path, SAVE_BUFFER_PATH_SIZE);
              save_filename = save_buffer_path;
       }

       FILE* file = fopen(save_filename,"w");
       if(file){
              save_ret = save(pstate, file, save_filename);
              mvprintw(0, 1, "Saved file in %s", save_filename);
              fclose(file);
              refresh();
              return save_ret;
       } else {
              display_comment(pstate, 2, "Couldn't save file `%s`, because of `%s`", save_filename, strerror(errno));
              refresh();
              return false;
       }
#undef SAVE_BUFFER_PATH_SIZE
}

bool
action_add_entry_command([[maybe_unused]] struct sstate* pstate)
{
#define DELTA_TIME_BUFFER_SIZE  256
#define COMMAND_BUFFER_SIZE     256
       display_comment(pstate, 1, "action: add_entry_command");
       char delta_time_buffer[DELTA_TIME_BUFFER_SIZE];
       char command_buffer[COMMAND_BUFFER_SIZE];
       long hours, minutes, seconds;

       if(!pstate->entries.count) return false;

       tui_entry("Time remaining from the due time when the command should execute(HH:MM:SS)",
                     pstate->height,pstate->width,256,delta_time_buffer,DELTA_TIME_BUFFER_SIZE);

       if(sscanf(delta_time_buffer, "%ld:%ld:%ld", &hours, &minutes, &seconds) == 3){
              if(hours < 0 || minutes < 0 || seconds < 0)
                     return false;
              struct calendar_entry* cal_entry = &pstate->entries.items[pstate->entry_selected_index];
              struct tm due_date = cal_entry->duedate;
              tui_entry("Alarm filename from ~/.alarms", pstate->height, pstate->width,
                            256, command_buffer, COMMAND_BUFFER_SIZE);

              time_t unix_delta = hours*3600+minutes*60+seconds;
              struct tm tm_now = *gmtime(&(time_t){time(NULL)});

              time_t unix_due_date = mktime(&due_date);
              time_t unix_now      = mktime(&tm_now);

              if(unix_due_date - unix_delta > unix_now){
                     time_t secs_yet =  unix_due_date - unix_delta - unix_now;
                     if(secs_yet <= 0){
                            return false;
                     }
                     int max_length = 6 + (int)log10((double)secs_yet) + 2 + 1 + 256 + 1;
                     char command_formatted[max_length];

                     pstate->entries.items[pstate->entry_selected_index].is_due_command = true;

                     strncpy(pstate->entries.items[pstate->entry_selected_index].due_command,
                                   command_buffer, strlen(command_buffer));
                     exec_due(command_buffer, secs_yet);
                     attron(COLOR_PAIR(PAIR_HIGHLIGHT));
                            mvprintw(0,1,"Command `%s`(will execute in %lds)", command_buffer, secs_yet);
                     attroff(COLOR_PAIR(PAIR_HIGHLIGHT));
                     getch();
                     refresh();
              } else {
                     return false;
              }
       }

       return false;

#undef DELTA_TIME_BUFFER_SIZE
#undef COMMAND_BUFFER_SIZE   
}



bool
action_add_entry([[maybe_unused]] struct sstate* pstate)
{
#define DESCRIPTION_BUFFER_SIZE  256
#define DATE_BUFFER_SIZE         256
#define PRIORITY_BUFFER_SIZE     256
       display_comment(pstate, 1, "action: add_entry");
       int ch;
       char description_buffer[DESCRIPTION_BUFFER_SIZE];
       char date_buffer[DATE_BUFFER_SIZE];
       bool is_due_date = true;
       bool is_date_time = false;
       char priority_buffer[PRIORITY_BUFFER_SIZE];
       int priority;
       struct tm tm_duedate = {0};
       struct tm tm_duedate_time = {0};
       struct tm tm_now = {0};
       size_t i = 0;

       tui_entry("Entry name", pstate->height, pstate->width, 100, description_buffer, DESCRIPTION_BUFFER_SIZE);
       box(stdscr, 0, 0); tui_entry("Entry priority(number)", pstate->height, pstate->width, 100, priority_buffer, PRIORITY_BUFFER_SIZE);
       box(stdscr, 0, 0); tui_entry("Entry due date (DD/MM/YYYY)", pstate->height, pstate->width, 100,date_buffer,DATE_BUFFER_SIZE);

       if(strptime(date_buffer, "%d/%m/%Y", &tm_duedate) == NULL){
              //fprintf(pstate->log, "Failed to parse date.");
              is_due_date = false;
       } else {
              tui_entry("Entry due time (hh:mm:ss)", pstate->height, pstate->width, 100, date_buffer, DATE_BUFFER_SIZE);

              if(strptime(date_buffer, "%H:%M:%S", &tm_duedate_time) != NULL){
                     is_date_time = true;
                     tm_duedate.tm_hour = tm_duedate_time.tm_hour;
                     tm_duedate.tm_min = tm_duedate_time.tm_min;
                     tm_duedate.tm_sec = tm_duedate_time.tm_sec;
              }
       }

       refresh();
       curs_set(0);
       time_t current_time = time(NULL);
       tm_now = *localtime(&current_time);
       // time_t due_time = mktime(&tm_duedate);
       struct calendar_entry new_entry = (struct calendar_entry){
             .duedate=tm_duedate,
             .is_due_date=is_due_date,
             .is_date_time=is_date_time,
             .is_due_command=false,
             .created_on=tm_now,
             .modified_on=tm_now,
             .priority=atoi(priority_buffer)
       };

       strncpy(new_entry.description,
                     description_buffer,
                     sizeof(new_entry.description));
       time_t due = mktime(&tm_duedate);
       if(pstate->entries.count && is_due_date){
              // auto sort into position
              for(size_t i = 0; i < pstate->entries.count; i++){
                     if(due < mktime(&pstate->entries.items[i].duedate)){
                            struct s_entries *da = &pstate->entries;

                            nob_da_reserve(da, da->count + 1);
                            da->count++;

                            // shifts to the right &pstate->entries.items[i]
                            memmove(&pstate->entries.items[i+1],&pstate->entries.items[i],
                                          sizeof(struct calendar_entry)*(pstate->entries.count-i+1));
                            pstate->entries.items[i] = new_entry;
                            pstate->modifications.entries = true;
                            break;
                     }
              }

              if(i == pstate->entries.count - 1){
                     nob_da_append(&pstate->entries, new_entry);
              }
       } else {
              nob_da_append(&pstate->entries, new_entry);
       }
       refresh();
       return true;
#undef DESCRIPTION_BUFFER_SIZE 
#undef DATE_BUFFER_SIZE        
#undef PRIORITY_BUFFER_SIZE    
}

[[noreturn]] bool
action_quit([[maybe_unused]] struct sstate* pstate){
       // action_save(pstate);
       exit(finish(pstate));
}

bool
action_show_helpmsg(struct sstate* pstate)
{
       display_comment(pstate, 1, "action: show_helpmsg");
       WINDOW* helpwin;
       size_t nulls = 0;
       size_t cur_nulls = 0;

       refresh(); // to prevent buffer errors *** NOTE: DO NOT REMOVE ***

       for(struct keybind* k = &keybinds[0];k-&keybinds[0]<keybinds_n;k++)
              if(k->help_msg == NULL) nulls++;

       helpwin = newwin(keybinds_n+2-nulls, maxlen+2, (pstate->height-keybinds_n+nulls)/2-1, (pstate->width-maxlen)/2-1);
       box(helpwin, 0, 0);
       mvwprintw(helpwin, 0, (maxlen-strlen(help_message_header))/2, "%s(%zu keys)", help_message_header, keybinds_n);

       for(int i = 0; i < keybinds_n; i++){ 
              if(keybinds[i].help_msg != NULL) // this means it's not meant to be displayed
                     mvwprintw(helpwin, i+1-cur_nulls, 3, keybinds[i].help_msg, keybinds[i].key);
              else cur_nulls++;
       }
       wrefresh(helpwin);
       getch();
       delwin(helpwin);
       return true;
}

void
visualize(struct sstate* pstate)
{

       char buffer[BUFF_SIZE];
       struct calendar_entry item;
       const char* prefix_no_hl = "-";
       const char* prefix_hl = ">";

       /*if(pstate->entries.count != (sizeof(pstate->entries.items) / sizeof(struct calendar_entry))){
              // readjust the count
              pstate->entries.count = sizeof(pstate->entries.items)/ sizeof(struct calendar_entry)
       }*/
       refresh();
       box(stdscr,0,0);

       // center message
       mvprintw(0,(pstate->width-strlen(top_bar_message))/2,"%s",top_bar_message);

       for(size_t i = 0; i < pstate->entries.count && i < pstate->height-2; i++){
              for(size_t j = 0; j < pstate->highlighted.count; j++)
                     if(pstate->highlighted.items[j] == i){ attron(COLOR_PAIR(PAIR_HIGHLIGHT)); break;}
              item = pstate->entries.items[i];
              if(i == pstate->entry_selected_index) attron(COLOR_PAIR(PAIR_SELECTED));
              attron(priority_attrs[item.priority]);
              if(item.is_due_date){
                     mvprintw(i+1, 3, "%02d/%02d/%04d",
                                   item.duedate.tm_mday, item.duedate.tm_mon+1, item.duedate.tm_year+1900);
                     if(item.is_date_time){
                            mvprintw(i+1, 3+STRLEN_DATE_STRING, " %02d:%02d:%02d",
                                          item.duedate.tm_hour, item.duedate.tm_min, item.duedate.tm_sec);
                     }
              }

              mvprintw(i+1, 3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING, " %s %s",  (i == pstate->entry_selected_index)? prefix_hl: prefix_no_hl,
                            pstate->entries.items[i].description);
              attroff(priority_attrs[item.priority]);
              if(i == pstate->entry_selected_index) attroff(COLOR_PAIR(PAIR_SELECTED));
       }
}

int 
mainloop(struct sstate* pstate)
{
		bool running = true;
		
		int x, y, ch;
		int prevheight, prevwidth;
		char c;
		WINDOW* helpwin;
        getmaxyx(stdscr, pstate->height, pstate->width);

        while(running){

               getmaxyx(stdscr, pstate->height, pstate->width);
               if(prevheight != pstate->height || prevwidth != pstate->width 
               || pstate->modifications.entries || pstate->modifications.highlight 
               || pstate->modifications.selection){
                      clear();
               }
               visualize(pstate);

               prevheight = pstate->height;
               prevwidth = pstate->width;



               if((ch = getch())){
                      for(size_t i = 0;i < keybinds_n;i++){ 
                             if(keybinds[i].action != NULL
                                           && keybinds[i].key == ch
                                           && (!keybinds[i].when
                                             || keybinds[i].when(*pstate, ch))) {
                                    keybinds[i].action(pstate);
                             }
                      }
               }
                      
        }
        return EXIT_SUCCESS;
}

int finish(struct sstate* pstate){
       if(pstate->log &&
          pstate->log != stdin &&
          pstate->log != stdout &&
          pstate->log != stderr){ // is not  a main buffer and not NULL
              fclose(pstate->log);
       }
       endwin();
       return EXIT_SUCCESS;
}
