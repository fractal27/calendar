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
#include "calendar.h"
#include "config.h"

#define STRLEN_DATE_STRING      (2+1+2+1+4)
#define STRLEN_TIME_STRING      (2+1+2+1+2)
#define BUFF_SIZE               100

#define max(a,b)  ((a > b)? a: b)
#define min(a,b)  ((a < b)? a: b)

const char* help_message_header = "HELP";
char filename_save_buffer[BUFF_SIZE];
size_t keybinds_n;
size_t maxlen = 0;

int 
init(struct sstate* pstate) { struct sstate state = {};
		*pstate = state;

		FILE* fp = fopen(LOGFILE_NAME,"w");

		initscr();
        start_color();

        init_pair(1, COLOR_BLACK, COLOR_YELLOW);
        init_pair(2, COLOR_YELLOW, COLOR_BLACK);
        init_pair(3, COLOR_RED, COLOR_BLACK);

		curs_set(0);
		cbreak();
        noecho();
		clear();
		// mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);

		//mouseinterval(0);  // Respond to mouse quickly
		keypad(stdscr, TRUE);
		printf("\033[?1003h\n"); // Enable mouse move events (drag)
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

		return 0;
}

int
clamp(int v, int min, int max){
       if(v < min) return min;
       if(v > max) return max;
       return v;
}


void 
action_selection_down([[maybe_unused]] struct sstate* pstate){
       if(pstate->entry_selected_index < pstate->entries.count-1) {
              pstate->entry_selected_index++;
       }
       mvprintw(0,3,"[down]");
}

void 
action_selection_up([[maybe_unused]] struct sstate* pstate){
       if(pstate->entry_selected_index > 0) {
              pstate->entry_selected_index--;
       }
       mvprintw(0,3,"[up]");
}

void 
action_highlight([[maybe_unused]] struct sstate* pstate){
       bool present = false;

       for(int i = 0; i < pstate->highlighted.count; i++){
              if(pstate->highlighted.items[i] == pstate->entry_selected_index){
                     present = true;
                     break;
              }
       }

       nob_da_append(&pstate->highlighted, pstate->entry_selected_index);
}


void
action_modify_entry_description([[maybe_unused]] struct sstate* pstate){
       if(!pstate->entries.count)
        return;
       char buffer[BUFF_SIZE];
       size_t description_len = strlen(pstate->entries.items[pstate->entry_selected_index].description);
       size_t i = 0;
       int ch;
       
       // erase characters
       for(int j = 0; j < description_len; j++)
              mvaddch(pstate->entry_selected_index+1,3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+j, ' ');

       
       curs_set(1);
       mvinch(pstate->entry_selected_index+1,3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+i);
       attron(COLOR_PAIR(2));
       while ((ch = wgetch(stdscr)) != '\n' && i < BUFF_SIZE - 1) {
              if (ch == KEY_MOUSE) continue;
              else if ((ch == KEY_BACKSPACE || ch == 127 || ch == 8) && i > 0) {
                     // Handle backspace
                     i--;
                     buffer[i] = '\0';

                     // Erase character on screen
                     attroff(COLOR_PAIR(2));
                     mvaddch(pstate->entry_selected_index+1,3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+i, ' ');
                     attron(COLOR_PAIR(2));
                     move(pstate->entry_selected_index+1,3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING+1+i);
                     refresh();
              } else if (ch >= 32 && ch <= 126) {  // Printable ASCII range
                     buffer[i] = ch;
                     mvaddch(pstate->entry_selected_index+1,3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING + i, ch);
                     refresh();
                     i++;
              }
       }
       attroff(COLOR_PAIR(2));
       buffer[i] = '\0';
       strncpy(pstate->entries.items[pstate->entry_selected_index].description,
                     buffer, strlen(buffer));
}
void
action_modify_entry_date([[maybe_unused]] struct sstate* pstate){
       if(!pstate->entries.count)
              return;

       struct calendar_entry current = pstate->entries.items[pstate->entry_selected_index];
       struct tm tm_duedate;

       size_t description_len = strlen(current.description);
       size_t i = 0;
       const size_t TIMESIZE = STRLEN_DATE_STRING + 1 + (current.is_date_time
                                                  ? STRLEN_TIME_STRING
                                                  : 0 ) + 1;

       int ch, next_character;

       if(!current.is_due_date)
              return;

       char buffer[TIMESIZE];
       char time_buff[TIMESIZE];
       const char* time_format_string;

       if(current.is_date_time){
              time_format_string = "%d/%m/%Y %H:%M:%S";
       } else {
              time_format_string = "%d/%m/%Y         ";
       }
       strftime(time_buff, TIMESIZE, time_format_string, &current.duedate);

       curs_set(1);
       mvinch(pstate->entry_selected_index+1,3+i);
       attron(COLOR_PAIR(2));
       while ((ch = wgetch(stdscr)) != '\n' && i < TIMESIZE-1) {
              if (ch == KEY_MOUSE) continue;
              else if ((ch == KEY_BACKSPACE || ch == 127 || ch == 8) && i > 0) {
                     // Handle backspace
                     i--;
                     buffer[i] = time_buff[i];

                     // Erase character on screen
                     attroff(COLOR_PAIR(2));
                     mvaddch(pstate->entry_selected_index+1,3+i, time_buff[i]);
                     
                     attron(COLOR_PAIR(2));
                     mvprintw(0,0,"i:%zu, timesize-1:%zu",i,TIMESIZE-1);
                     move(pstate->entry_selected_index + 1, 3 + i);
                     refresh();
              } else if (ch <= '9' && ch >= '0') {
                     buffer[i] = ch;
                     mvaddch(pstate->entry_selected_index + 1, 3 + i , ch);
                     
                     next_character = mvinch(pstate->entry_selected_index + 1, 3 + i + 1 );
                     // fprintf(pstate->log, "next character is '%c'\n",next_character);
                     if((char)next_character == '/'
                     || (char)next_character == ' '
                     || (char)next_character == ':'){
                            if(i + 1 < BUFF_SIZE - 2){
                                   i++;
                                   mvaddch(pstate->entry_selected_index + 1, 3 + i, (char)next_character);
                                   buffer[i] = (char)next_character;
                            }
                     }
                     refresh();
                     i++;
                     mvprintw(0,0,"i:%zu, timesize-1:%zu",i,TIMESIZE-1);
              }
       }
       refresh();
       attroff(COLOR_PAIR(2));
       while(i < TIMESIZE-1){
              buffer[i] = time_buff[i];
              i++;
       }

       buffer[i] = '\0';

       if(strptime(buffer, time_format_string, &tm_duedate) == NULL){
              attron(COLOR_PAIR(3));
              mvprintw(0,0,"Error: Time format not compliant.");
              attroff(COLOR_PAIR(3));
              return;
       }
       pstate->entries.items[pstate->entry_selected_index].duedate = tm_duedate;
}


char*
tui_entry(const char* entry_title, 
              uint32_t mainwindow_height, uint32_t mainwindow_width,
              uint32_t entry_width,uint32_t offset_y){
       WINDOW* entrywin;
       char buffer[BUFF_SIZE];
       size_t i = 0;
       bool erased = false;
       int ch;

       refresh(); // to prevent buffer errors *** NOTE: DO NOT REMOVE ***
       box(stdscr,0,0);
       entrywin = newwin(1+2,BUFF_SIZE,(mainwindow_height-3)/2,(mainwindow_width-entry_width)/2);
       wrefresh(entrywin);
       mvwprintw(entrywin,0,(BUFF_SIZE-sizeof(entry_title)/sizeof(char)+1)/2,"%s", entry_title);
       box(entrywin,0,0);

       curs_set(1);
       mvwinch(entrywin,1,1);

       while ((ch = wgetch(entrywin)) != '\n' && i < BUFF_SIZE - 1) {
              box(entrywin,0,0);
              if (ch == KEY_MOUSE) continue;
              else if ((ch == KEY_BACKSPACE || ch == 127 || ch == 8) && i > 0) {
                     // Handle backspace
                     i--;
                     buffer[i] = '\0';

                     // Erase character on screen
                     mvwaddch(entrywin, 1, 1 + i, ' ');
                     wmove(entrywin, 1, 1 + i);
                     wrefresh(entrywin);
                     erased = true;
              } else if (ch >= 32 && ch <= 126) {  // Printable ASCII range
                     buffer[i] = ch;
                     mvwaddch(entrywin, 1, 1 + i, ch);
                     wrefresh(entrywin);
                     i++;
              }
       }
       buffer[i] = '\0';
       delwin(entrywin);
       clear();

       return strdup(buffer);
}

void
load(struct sstate* pstate, FILE* file, const char* filename)
{
       fread(&pstate->entries.count,sizeof(size_t),1,file);
       nob_da_reserve(&pstate->entries,pstate->entries.count);
       if(fread(pstate->entries.items,sizeof(struct calendar_entry),pstate->entries.count,file))
              strncpy(filename_save_buffer,filename,BUFF_SIZE-1);
}
void
save(struct sstate* pstate, FILE* file, const char* filename){
       fwrite(&pstate->entries.count,sizeof(size_t),1,file);
       if(fwrite(pstate->entries.items,sizeof(*pstate->entries.items)*pstate->entries.count,pstate->entries.count,file))
              strncpy(filename_save_buffer,filename,BUFF_SIZE-1);
       fflush(file);
}

void 
action_load([[maybe_unused]] struct sstate* pstate)
{
       char* load_filename = tui_entry("Load in path:", pstate->height, pstate->width, 100, +1);
       const size_t load_filename_sizeof = sizeof(load_filename);
       FILE* file = fopen(load_filename,"r");

       if(file){
              load(pstate,file, load_filename);
              fclose(file);
       } else {
              mvprintw(0,0, "Couldn't load file `%s`, because of `%s`", load_filename, strerror(errno));
       }
       refresh();
}
void 
action_save([[maybe_unused]] struct sstate* pstate)
{
       char* save_filename;
       if(*filename_save_buffer != '\0')
              save_filename = &filename_save_buffer[0];
       else   save_filename = tui_entry("Save in path:", pstate->height, pstate->width, 100, +1);

       FILE* file = fopen(save_filename,"w");
       if(file){
              save(pstate,file,save_filename);
              mvprintw(0,1, "Saved file in %s", save_filename);
              fclose(file);
       } else {
              mvprintw(0,1, "Couldn't save file `%s`, because of `%s`", save_filename, strerror(errno));
       }
       refresh();
}

void
action_add_entry([[maybe_unused]] struct sstate* pstate)
{
       int ch;
       char* description_buffer;
       char* date_buffer;
       bool is_due_date = true;
       bool is_date_time = false;
       char* priority_buffer;
       int priority;
       struct tm tm_duedate = {0};
       struct tm tm_duedate_time = {0};
       struct tm tm_now = {0};
       size_t i = 0;

       description_buffer = tui_entry("Entry name", pstate->height, pstate->width, 100, -2);
       box(stdscr,0,0);
       priority_buffer = tui_entry("Entry priority(number)", pstate->height, pstate->width, 100, +4);
       date_buffer = tui_entry("Entry due date (DD/MM/YYYY)", pstate->height, pstate->width, 100, +1);

       if(strptime(date_buffer, "%d/%m/%Y", &tm_duedate) == NULL){
              fprintf(pstate->log, "Failed to parse date.");
              is_due_date = false;
       } else {
              date_buffer = tui_entry("Entry due time (hh:mm:ss)", pstate->height, pstate->width, 100, +1);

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
             .created_on=tm_now,
             .modified_on=tm_now,
             .priority=atoi(priority_buffer)
       };

       strncpy(new_entry.description,
                     description_buffer,
                     sizeof(new_entry.description));
       nob_da_append(&pstate->entries,new_entry);
       refresh();
}

void
action_quit([[maybe_unused]] struct sstate* pstate){
       // action_save(pstate);
       exit(finish(pstate));
}
void
action_show_helpmsg(struct sstate* pstate)
{
       WINDOW* helpwin;
       size_t nulls = 0;
       size_t cur_nulls = 0;

       refresh(); // to prevent buffer errors *** NOTE: DO NOT REMOVE ***

       for(struct keybind* k = &keybinds[0];k-&keybinds[0]<keybinds_n;k++)
              if(k->help_msg == NULL) nulls++;

       helpwin = newwin(keybinds_n+2-nulls,maxlen+2,(pstate->height-keybinds_n+nulls)/2-1,(pstate->width-maxlen)/2-1);
       box(helpwin,0,0);
       mvwprintw(helpwin,0,(maxlen-strlen(help_message_header))/2,"%s-%zu", help_message_header, keybinds_n);

       for(int i = 0; i < keybinds_n; i++){ 
              if(keybinds[i].help_msg != NULL) // this means it's not meant to be displayed
                     mvwprintw(helpwin,i+1-cur_nulls,3,keybinds[i].help_msg, keybinds[i].key);
              else cur_nulls++;
       }
       wrefresh(helpwin);
       getch();
       delwin(helpwin);
}

void
visualize(struct sstate* pstate)
{

       char buffer[BUFF_SIZE];
       struct calendar_entry item;
       const char* suffix_hl = "(#)";
       const char* suffix_no_hl = "( )";

       for(size_t i = 0; i < pstate->entries.count; i++){
              //for(size_t j = 0; j < pstate->highlighted.count; j++)
                     //if(pstate->highlighted.items[j] == i){ mvprintw(i+1,0,"\e[42m"); break; }
              item = pstate->entries.items[i];
              if(i == pstate->entry_selected_index) attron(COLOR_PAIR(1));
              attron(priority_attrs[item.priority]);
              if(item.is_due_date){
                     mvprintw(i+1,3,"%02d/%02d/%04d",
                                   item.duedate.tm_mday,item.duedate.tm_mon+1,item.duedate.tm_year+1900);
                     if(item.is_date_time){
                            mvprintw(i+1,3+STRLEN_DATE_STRING," %02d:%02d:%02d",
                                          item.duedate.tm_hour,item.duedate.tm_min,item.duedate.tm_sec);
                     }
              }

              mvprintw(i+1,3+STRLEN_DATE_STRING+1+STRLEN_TIME_STRING," %s" /*%s"*/, pstate->entries.items[i].description
                            /*,(i == pstate->entry_selected_index)? suffix_hl: suffix_no_hl*/);
              mvprintw(i+1,pstate->width-((int)log10(item.priority)+1+3),"[%d]", item.priority);
              attroff(priority_attrs[item.priority]);
              if(i == pstate->entry_selected_index) attroff(COLOR_PAIR(1));
       }
}

int 
mainloop(struct sstate* pstate)
{
		bool running = true;
		
		int x, y, ch;
		int prevheight, prevwidth;
		char c;
		double scale, real, imag;
		WINDOW* helpwin;
        box(stdscr,0,0);
        while(running){

               getmaxyx(stdscr,pstate->height,pstate->width);
               if(prevheight != pstate->height || prevwidth != pstate->width){
                      refresh();
               }

               prevheight = pstate->height;
               prevwidth = pstate->width;


               visualize(pstate);

               if((ch = getch())){
                      box(stdscr,0,0);
                      for(size_t i = 0;i < keybinds_n;i++){ 
                             if(keybinds[i].action != NULL
                                           && keybinds[i].key == ch
                                           && (!keybinds[i].when
                                             || keybinds[i].when(*pstate,ch))) {
                                    keybinds[i].action(pstate);
                             }
                      }
               }
                      
        }
        return 0;
}

int finish(struct sstate* pstate){
       if(pstate->log &&
          pstate->log != stdin &&
          pstate->log != stdout &&
          pstate->log != stderr){ // is not  a main buffer
              pclose(pstate->log);
       }
       endwin();
       return 0;
}
