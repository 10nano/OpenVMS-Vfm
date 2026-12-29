/*
**      Copyright (c) 1991-2005 VTfm.  All rights reserved.
**
**                      Norton Commander Style
**                   Video Terminals File Manager
**                           VMS-version
**
**      Author: Vladimir K. Vershinin, Moscow, Russia
**      E-mail: vershinin-vk@tochka.ru
*/

/*
 *      Copyright (c) 2026 Vfm - GPL License
 *      Vfm - like Norton Commander File Manager for OpenVMS x86
 *      Author: Jerzy Wrobel Poland
 *      E-mail: jerzy.wrobel@protonmail.com
 *
 *      23-DEC-2026 Modernization to current versions of OpenVMS x86 and modern keyboards
 *              - Startup with active panel in current DCL default directory
 *              - Display file sizes in blocks or human-readable units according to SET PROCESS/UNITS
 *              - Add fast Esc support alongside KP0 in F1 mode and update F9 help
 *              - Display the current default device and directory on exit
 *
 *      25-DEC-2026
 *              - Show selected files and directories in bold alongside the asterisk
 *
 *      26-DEC-2026 Start work on a modern version of a Norton Commander-style file manager for
 *                  OpenVMS that runs on PC keyboards using a VT terminal emulator such as PuTTY.
 *                  The program has been tested on OpenVMS IA64 and x86 platforms.
 *
*/

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stat.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#include <errno.h>
#include <descrip.h>
#include <ssdef.h>
#include <smgdef.h>
#include <strdef.h>
#include <rmsdef.h>
#include <fab.h>
#include <nam.h>
#include <xab.h>
#include <rab.h>
#include <dvidef.h>
#include <dcdef.h>
#include <tpadef.h>
#include <fscndef.h>
#include <iodef.h>
#include <syidef.h>
#include <jpidef.h>
#include <ttdef.h>
#include <tt2def.h>
#include <libfildef.h>
#include <lnmdef.h>

#ifdef NAML
	#include <cvtfnmdef.h>
	#include <ppropdef.h>
#endif

/*=== For user customization ===*/

/* @VFM PERF defines VFM_PERF at compile time. */

#define VFM_CONF_FILE	"SYS$LOGIN:Vfm$conf.ini"
#define VFM_CONF_LOGICAL "VFM$CONFIG"
#define VFM_ENV_FILE	"SYS$LOGIN:Vfm$env.dat"

#define VFM_HISTORY_FILE "SYS$LOGIN:Vfm$history.dat"
#define MAX_COMM_QUA	1000	 /* Quantity */
#define MAX_COMM_LEN	4096     /* Bytes    */
#define MAX_DIR_FQUA	8192     /* Quantity */
#define REC_BUFF_SIZE	127      /* Blocks   */

/*==============================*/

#define NO_BORDER	0
#define LINE_ADV	1
#define WRAP_FLAG	1
#define ERASE_FLAG	0
#define	CURSOR_TO_HOME	printf("\033[H")
#define	INST_LAT_FONT	printf("\033[62;1\"p\033\033\033(B")
#define PAK_MESS	printf("\n%s",vtfm_bgt[8]+1)

#define LNM$M_CASE_BLIND	0x2000000
#define LIB$M_FIL_LONG_NAMES	4

extern int	LIB$CREATE_DIR(),
		LIB$FIND_FILE(),
		LIB$FIND_FILE_END(),
		LIB$GETDVI(),
		LIB$GETJPI(),
		LIB$GETSYI(),
		LIB$SET_LOGICAL(),
		LIB$SPAWN(),
		LIB$TABLE_PARSE();

extern int	SMG$CHANGE_RENDITION(),
		SMG$CHANGE_VIRTUAL_DISPLAY(),
		SMG$CREATE_PASTEBOARD(),
		SMG$CREATE_VIRTUAL_DISPLAY(),
		SMG$CREATE_VIRTUAL_KEYBOARD(),
		SMG$DELETE_CHARS(),
		SMG$DELETE_PASTEBOARD(),
		SMG$DELETE_VIRTUAL_DISPLAY(),
		SMG$DELETE_VIRTUAL_KEYBOARD(),
		SMG$ERASE_CHARS(),
		SMG$ERASE_DISPLAY(),
		SMG$ERASE_PASTEBOARD(),
		SMG$FIND_CURSOR_DISPLAY(),
		SMG$GET_DISPLAY_ATTR(),
		SMG$FLUSH_BUFFER(),
		SMG$READ_FROM_DISPLAY(),
		SMG$INSERT_CHARS(),
		SMG$INVALIDATE_DISPLAY(),
		SMG$LABEL_BORDER(),
		SMG$PASTE_VIRTUAL_DISPLAY(),
		SMG$PUT_CHARS(),
		SMG$PUT_LINE(),
		SMG$READ_KEYSTROKE(),
		SMG$RESTORE_PHYSICAL_SCREEN(),
		SMG$RETURN_CURSOR_POS(),
		SMG$RING_BELL(),
		SMG$SAVE_PHYSICAL_SCREEN(),
		SMG$SCROLL_DISPLAY_AREA(),
		SMG$SET_CURSOR_ABS(),
		SMG$SET_KEYPAD_MODE(),
		SMG$UNPASTE_VIRTUAL_DISPLAY();

extern int	STR$MATCH_WILD();

extern int	SYS$ASSIGN(),
		SYS$CLOSE(),
		SYS$CONNECT(),
		SYS$CREATE(),
#ifdef NAML
		SYS$CVT_FILENAME(),
#endif
		SYS$DASSGN(),
		SYS$ERASE(),
		SYS$FILESCAN(),
		SYS$GETMSG(),
		SYS$IDTOASC(),
		SYS$NUMTIM(),
		SYS$OPEN(),
		SYS$QIOW(),
		SYS$READ(),
		SYS$RENAME(),
		SYS$SETDDIR(),
#ifdef NAML
		SYS$SET_PROCESS_PROPERTIESW(),
#endif
		SYS$TRNLNM(),
		SYS$WRITE();

extern int	TPU$TPU();

globalvalue	TPU$_SUCCESS,
		TPU$_EXITING,
		TPU$_QUITTING;

extern int	FSPEC_ST_TBL,
		FSPEC_KW_TBL;

int	str_centr_pos(),
	probe_dir_cont(),
	probe_file_exist(),
	get_max_fver(),
	get_phys_disk_name(),
	delete_subdir_tree(),
	copmov_subdir_tree(),
	scan_file_spec(),
	copy_proc(),
	translate_lnm(),
	translate_dirlnm(),
	parse_file_spec(),
	dir_last_point_pos(),
	fspec_for_cmp(),
	fspec_compare(),
	chk_substr_wocircum();

void	get_sysmsg(),
	set_term_pasthru(),
	get_term_row_col(),
	set_term_row_col(),
	start_session(),
	end_session(),
	set_def_dir(),
	chg_oper_dir(),
	cursor_to_br(),
	ring_bell(),
	disp_w_label(),
	cre_s_str_desc(),
	str_toupper(),
	fspec_toupper(),
	dspec_toupper(),
	read_dir(),
	paste_dir_w(),
	sys_file_scan(),
	chg_dir_brack_comma(),
	disp_ext_fspec(),
	disp_dir_cont(),
	file_bar_on(),
	file_bar_off(),
	prev_dir_file(),
	next_dir_file(),
	disp_file_stat(),
	set_file_selp(),
	prev_dir_page(),
	next_dir_page(),
	pf1_key_handler(),
	erase_dir_w(),
	cr_key_handler(),
	refresh_screen(),
	rotate_dir_w(),
	find_dir_cpos(),
	restore_dir_cont(),
	disp_mess(),
	spawn_proc(),
	cok_bar_on(),
	cok_bar_off(),
	cok_handler(),
	fspec_remsp(),
	input_w_line(),
	accept_wild_spec(),
	un_sel_files(),
	find_files(),
	cre_paste_filew(),
	delete_files(),
	copy_renmov_files(),
	goto_dir(),
	edit_file(),
	view_file(),
	make_dir(),
	fkey_desc(),
	free_comm_memory(),
	alloc_dir_memory(),
	free_dir_memory(),
	dup_dir_cont(),
	comm_handler(),
	clear_terminal(),
	save_envir(),
	restore_envir(),
	insmem_exit();

static	char	*vtfm_bgt[]=
	{
	"",							/* [0] */
	"                Vfm",
	"        OpenVMS File Manager",
	"           Version 1.0-0",
	"             by 10nano",
	"        Based on VTfm 2.3-A",
	"      by Vladimir K. Vershinin",
	"",
	" Press any key... ",
	" Reading directories... ",
	"Bad or inappropriate device",				/* [10] */
	"Invalid directory specification",
	"Directory not found",
	"Device is not ready",
	"Node is unknown or unreachable",
	"No files found",
	"Access to directory denied",
	"Unexpected RMS error %u",
	"Access denied or file not found",
	"/UP-DIR/",
	"/SUB-DIR/",						/* [20] */
	"Invalid file specification",
	" DELETING... ",
	"selected file",
	"",							/* [24] unused */
	"/ROOT-DIR/",
	".DIR",
	"F1",
	"GotoVMS",
	" F2",
	"GotoDir",						/* [30] */
	" F3",
	"View",
	" F4",
	"Edit",
	" F5",
	"Copy",
	" F6",
	"RenMov",
	" F7",
	"MkDir",						/* [40] */
	" F8",
	"Delete",
	" F9",
	"Help",
	"F10",
	"Quit",
	"*.*;*",
	"Logical name translation error",
	".DIR;32768",
	"EXE",							/* [50] */
	"COM",
	"RUN ",
	"Error in directory name",
	" EDIT ",
	"block",
	" DELETE ",
	"byte",
	"",
	" QUIT ",
	"Do you really want to quit the Vfm session?",		/* [60] */
	"Wildcard symbols % ? * required",
	" SET DEFAULT ",
	" SELECT ",
	" DESELECT ",
	" SET MASK ",
	" will be DELETED",
	"Current file",
#ifdef VFM_PERF
	"(PERF)",
#else
	"(Vfm)",
#endif
	"",
	"TPU$JOURNAL",						/* [70] */
	"SYS$SCRATCH:",
	".TPU$JOURNAL;*",
	"Cannot create a subprocess",
	" EDIT ",
	"Do you wish to CONTINUE operation?",
	"Do you wish to RECOVER this file?",
	" CREATE/DIRECTORY ",
	"Nondirectory .DIR;1-file with such name already exists",
	"(to return to Vfm simply LOgout)",
	"Directory already exists",				/* [80] */
	" RENAME OR MOVE",
	" CURRENT FILE",
	"SELECTED FILE",
	" TO ",
	" RENAMING OR MOVING... ",
	" COPY",
	"",
	" COPYING... ",
	"",
	"Invalid directory name",				/* [90] */
	"",
        " KEYBOARD SHORTCUTS ",
        " GENERAL                        INPUT & CLI                         ", //  1
        "   Escape . . . . . . . [Esc]     Go to line start. . . . . . . ^H  ", //  2
        "   Refresh. . . . . . . . ^R      Go to end of line . . . . . . ^E  ", //  3
        "                                  Delete character . . . . . . [BS] ", //  4
        " PANELS                           Delete to line start. . . . . ^U  ", //  5
        "   Switch panels. . . . [Tab]     Delete line . . . . . . . . . ^X  ", //  6
        "   Rotate panels. . . . . ^W                                        ", //  7
        "                                COMMAND LINE                        ", //  8  /* [100] */
        " ACTIVE PANEL                     Insert current file name. . . ^F  ", //  9
        "   Next page . . . . . [PgDn]     Insert current directory path ^D  ", // 10
        "   Last page . . [F12],[PgDn]     Recall previous command . . . ^V  ", // 11
        "   Previous page . . . [PgUp]     Recall next command . . . . . ^N  ", // 12
        "   First page. . [F12],[PgUp]                                       ", // 13
        "   Toggle blocks/bytes. . ^B    OTHER                               ", // 14
        "   Toggle full/split. . . ^A      Set active to SYS$LOGIN . . . ^L  ", // 15
        "   Set panel mask. . . [Home]     Set other to current dir. . . ^_  ", // 16
        "   Toggle selection . . [Ins]     Insert [000000] at cursor . . ^]  ", // 17
        "   Select by pattern. . [End]     Save CLI history. . . . . . [F11] ", // 18  /* [110] */
        "   Deselect by pattern. [Del]     Delete saved history. [F12],[F11] ", // 19
        "                                                                    ", // 20
        "     Sort by Name|Date|Size (full panel only) . . . [F12],N|D|S     ", // 21
        "                                                                    ", // 22
	"",
	"",
	"",
	"",							/* [118] */
	"TPU",
	"/READ_ONLY/NOJOURNAL ",				/* [120] */
	"/RECOVER "
	};

static	char	ext_file_spec[802],
		comm_prompt[80],
		rec_buff[REC_BUFF_SIZE*512];

static	short	key_pr;

static	int	prev_term_rq,
		prev_term_cq,
		term_row_qua,
		term_col_qua,
		pstb_id,
		keyb_id,
		main_w,
		pan_orient,	/* 0 if left/right panels	*/
				/* 1 if top/bottom panels	*/

		oper_dir,	/* 0 if left or top panel	*/
				/* 1 if right or bottom panel	*/

		fsm_unit,	/* 0 if file size in bytes	*/
				/* 1 if file size in blocks	*/
		comm_w,
		comm_w_cq,
		comm_col=1,
		comm_cpos=0,
		comm_stack_qua=0,
		comm_stack_cpos=0;

static	struct
	{
		int	disp_id,
			row_qua,
			col_qua,
			s_row,
			s_col;
	}
		cur_dir_w[4][3],split_dir_w[2][3];

/* Ctrl+A is remembered even while Ctrl+W shows the side-by-side layout. */
static int full_panel;

static int single_panel(void)
{
	return pan_orient && full_panel;
}

static void toggle_full_panel(void);
static void sync_other_panel(void);
static void unpaste_panels(void);

static	struct	dsc$descriptor_s s_str_desc =
		{0,DSC$K_DTYPE_T,DSC$K_CLASS_S};

static  struct  dsc$descriptor_d d_str_desc =
                {0,DSC$K_DTYPE_T,DSC$K_CLASS_D};

static	struct	stat file_info;

static	struct	tm *file_ctime;

static char command_line[MAX_COMM_LEN];
static char *history[MAX_COMM_QUA];

struct	tag_dir_parms
	{
		char	dir_spec[3200],
			find_spec[800],
			sel_spec[800];
		int	dir_fqua,
			ord_fqua,
			sel_fqua,
			dir_cpos,
			dir_wpos;
	};

static	struct	tag_dir_parms cur_dir_parms[2];
static	struct	tag_dir_parms old_dir_parms[2];

struct	tag_dir_cont
	{
		 char	file_spec[800],
			file_selp,	/* ' ' if not selected */
					/* '*' if selected */

			file_type;	/* < 0 if Message: */
					/*     -3 if Root directory */
					/*     -2 if not Root directory */
					/*        and dir ctime not exists */
					/*     -1 if not Root directory */
					/*        and dir ctime exists */
					/*  0 if access denied */
					/*  1 if File */
					/*  2 if Directory */

		 short	file_cdt[6];	/* [0]-[5]: yyyy-mm-dd hh:mm:ss */
	};

static	struct	tag_dir_cont *cur_dir_cont[2][MAX_DIR_FQUA];
static	struct	tag_dir_cont *old_dir_cont[2][MAX_DIR_FQUA];
static	struct	tag_dir_cont *ord_dir_file[MAX_DIR_FQUA];

static	struct	fscndef	fspec_ival[8]=	{{0,FSCN$_NODE,0},
					 {0,FSCN$_DEVICE,0},
					 {0,FSCN$_ROOT,0},
					 {0,FSCN$_DIRECTORY,0},
					 {0,FSCN$_NAME,0},
					 {0,FSCN$_TYPE,0},
					 {0,FSCN$_VERSION,0},
					 {0,0,0}};

struct	fspec_item_name
	{
		char	name[3200];
	};

static	struct	fspec_item_name	fspec_item[7];

static	struct
	{
		unsigned short	eqvlnm_buff_len,
				item_code;
			 void	*eqvlnm_buff_addr,
			 	*eqvlnm_len_addr;
			  int	term;
	}
		eqvlnm_item;

static	int	eqv_lnm_len;

/* ENTER associations are read once. Search newer rules first. */
enum enter_action { ENTER_NONE, ENTER_EXEC, ENTER_RUN, ENTER_VIEW, ENTER_EDIT };

struct enter_rule
{
	struct enter_rule *next;
	enum enter_action action;
	char *type;
};

static struct enter_rule *enter_rules;
static int splash_disabled=0;

struct file_tool {
	char external[MAX_COMM_LEN];
	int pause_after;
};
static struct file_tool viewer={"",1}, editor={"",1};

static char *trim_config(char *s)
{
	char *end;

	s+=strspn(s," \t");
	end=s+strlen(s);
	while (end>s && strchr(" \t\r\n",end[-1])) end--;
	*end='\0';
	return s;
}

/* All values may be quoted. Only External is case-sensitive. */
static char *config_value(char *value,int is_external)
{
	char *p,*end;

	value=trim_config(value);
	if (*value=='"')
	{
		p=end=++value;
		while (*p)
		{
			if (*p=='"')
			{
				if (p[1]!='"') break;
				p++;  /* A doubled quote represents one literal quote. */
			}
			*end++=*p++;
		}
		if (!*p) return NULL;
		p=trim_config(p+1);
		if (*p && *p!='!' && *p!=';') return NULL;
		*end='\0';
		if (is_external) return value;
	}
	else
	{
		/* Keep VMS version numbers in external procedure names. */
		for (p=value; *p; p++)
			if (*p=='!' || (*p==';' && (!is_external || p==value ||
			    p[-1]==' ' || p[-1]=='\t'))) break;
		*p='\0';
	}
	value=trim_config(value);
	str_toupper(value);
	return value;
}

/* [Colors] overrides are independent. An unset component keeps its
 * terminal default, including the reversed defaults of SMG labels. */
enum color_area { C_TOP, C_SELECT, C_MAIN, C_PROMPT, C_CLI,
                  C_BOTTOM_FN, C_BOTTOM, C_INS, C_POPUP, C_COUNT };
static const char *color_names[C_COUNT]={
	"TOP","SELECT","MAIN","PROMPT","CLI","BOTTOMFN","BOTTOM","INS","POPUP"
};
static struct color_pair {
	char back[20], fore[20]; /* ANSI RGB components, stored as R;G;B */
} palette[C_COUNT];
static int colors_enabled;

/* OpenVMS time in 100 ns units, also used to throttle progress updates. */
extern int SYS$GETTIM();
static long long clock_ticks(void)
{
	long long t=0;
	return (SYS$GETTIM(&t)&1) ? t : 0;
}

/* VFM_PERF only. No profiling counters or log I/O in a normal build.
 * One row per operation, no file names or input text. Only time complete
 * actions which cannot wait for interactive input. Phase times are additive
 * within each column; total includes the final SMG flush. */
#ifdef VFM_PERF
#define PERF_CAP 2048
typedef long long perf_time;
struct perf_sample {
	const char *action;
	int files[2],scans[2],copied[2],draws[2];
	int active,mode,rgb,entries[2],opens[2],failed[2],hits,misses,bytes,writes;
	perf_time total,scan[2],copy[2],meta[2],draw[2],layout,paint;
};
static struct perf_sample perf,perf_log[PERF_CAP];
static unsigned int perf_count;
static perf_time perf_start;

static perf_time perf_elapsed(perf_time t)
{
	perf_time now=clock_ticks();
	return t && now>=t ? now-t : 0;
}

static void perf_begin(const char *action)
{
	memset(&perf,0,sizeof perf);
	perf.action=action ? action : "Other";
	perf_start=action ? clock_ticks() : 0;
}

static const char *perf_key(int key)
{
	switch (key)
	{
	case SMG$K_TRM_UP: return "Up";
	case SMG$K_TRM_DOWN: return "Down";
	case SMG$K_TRM_PREV_SCREEN: return "PgUp";
	case SMG$K_TRM_NEXT_SCREEN: return "PgDn";
	case SMG$K_TRM_HT: return "Tab";
	case SMG$K_TRM_INSERT_HERE: return "Ins";
	case SMG$K_TRM_CTRLB: return "Ctrl-B";
	case SMG$K_TRM_CTRLW: return "Ctrl-W";
	case SMG$K_TRM_CTRLR: return "Ctrl-R";
	case 1: return "Ctrl-A";
	case 12: return "Ctrl-L";
	case 31: return "Ctrl-_";
	}
	return NULL;
}

/* Index zero may be a parent link or a message, not a file. */
static int perf_files(int panel)
{
	return cur_dir_parms[panel].dir_fqua+1-
		(cur_dir_cont[panel][0]->file_type<0);
}

static void perf_finish(void)
{
	SMG$FLUSH_BUFFER(&pstb_id);
	perf.total=perf_start ? perf_elapsed(perf_start) : -1;
	perf.mode=single_panel() ? 2 : pan_orient ? 1 : 0;
	perf.active=oper_dir;
	perf.files[0]=perf_files(0);
	perf.files[1]=perf_files(1);
	perf.rgb=colors_enabled;
	perf_log[(perf_count++)%PERF_CAP]=perf;
}

/* Log only at normal exit. Let RMS translate the directory logical and
 * allocate a new version. Never silently redirect a broken VFM$LOG. */
static void perf_save(void)
{
	$DESCRIPTOR(table,"LNM$FILE_DEV");
	$DESCRIPTOR(name,"VFM$LOG");
	unsigned int i=perf_count>PERF_CAP ? perf_count-PERF_CAP : 0;
	int status,ok,end=0;
	char *path,full_name[4096],*version;
	FILE *fp;
	struct perf_sample *p;

	status=SYS$TRNLNM(&LNM$M_CASE_BLIND,&table,&name,0,&end);
	path=status==SS$_NOLOGNAM ? "SYS$SCRATCH:Vfm$perf.log" : "VFM$LOG:Vfm$perf.log";
	fp=fopen(path,"w","shr=nil","rfm=stmlf","rat=cr","mrs=0");
	if (!fp) { printf("Cannot create %s\n",path); return; }
	fputs("seq,action,mode,active,rgb,total_ms,scan0_ms,scan1_ms,found0,found1,"
	      "meta0_ms,meta1_ms,opens0,opens1,failed0,failed1,owner_hits,owner_misses,"
	      "layout_ms,draw0_ms,draw1_ms,paint_ms,rgb_bytes,rgb_writes,"
	      "files0,files1,scans0,scans1,copied0,copied1,copy0_ms,copy1_ms,draws0,draws1\n",fp);
	for (;i<perf_count;i++)
	{
		p=&perf_log[i%PERF_CAP];
		fprintf(fp,"%u,%s,%s,%d,%d,",i+1,p->action,
			p->mode==2 ? "Full" : p->mode ? "Horizontal" : "Vertical",
			p->active,p->rgb);
		if (p->total>=0) fprintf(fp,"%.3f",p->total/10000.0);
		fprintf(fp,",%.3f,%.3f,%d,%d,%.3f,%.3f,%d,%d,%d,%d,%d,%d,"
			"%.3f,%.3f,%.3f,%.3f,%d,%d,",
			p->scan[0]/10000.0,p->scan[1]/10000.0,p->entries[0],p->entries[1],
			p->meta[0]/10000.0,p->meta[1]/10000.0,p->opens[0],p->opens[1],
			p->failed[0],p->failed[1],p->hits,p->misses,p->layout/10000.0,
			p->draw[0]/10000.0,p->draw[1]/10000.0,p->paint/10000.0,
			p->bytes,p->writes);
		fprintf(fp,"%d,%d,%d,%d,%d,%d,%.3f,%.3f,%d,%d\n",
			p->files[0],p->files[1],p->scans[0],p->scans[1],
			p->copied[0],p->copied[1],p->copy[0]/10000.0,p->copy[1]/10000.0,
			p->draws[0],p->draws[1]);
	}
	/* Keep the logical name, taking the version from this open file. */
	version=fgetname(fp,full_name,1) ? strrchr(full_name,';') : NULL;
	ok=!ferror(fp);
	if (fclose(fp)!=0 || !ok) printf("Incomplete write to %s\n",path);
	else printf("Vfm performance log: %s%s\n",path,version ? version : "");
}

#define PERF(x) do { x; } while (0)
#define PERF_TIMER perf_time perf_tick;
#define PERF_START() PERF(perf_tick=clock_ticks())
#define PERF_STOP(field) PERF(perf.field+=perf_elapsed(perf_tick))
#else
#define PERF(x) ((void)0)
#define PERF_TIMER
#define PERF_START() ((void)0)
#define PERF_STOP(field) ((void)0)
#endif


static int set_color(struct color_pair *target,const char *key,const char *value)
{
	int i,area,fore,rgb[3];
	size_t n;
	char *end;
	long v;

	for (area=0; area<C_COUNT; area++)
	{
		n=strlen(color_names[area]);
		if (strncmp(key,color_names[area],n)) continue;
		if (!strcmp(key+n,"FORE")) fore=1;
		else if (!strcmp(key+n,"BACK")) fore=0;
		else continue;

		for (i=0; i<3; i++)
		{
			value+=strspn(value," \t");
			if (*value<'0' || *value>'9') return 0;
			v=strtol(value,&end,10);
			if (v>255) return 0;
			rgb[i]=(int)v;
			end+=strspn(end," \t");
			if (i<2 && *end!=',') return 0;
			if (i==2 && *end) return 0;
			value=end+(i<2);
		}
		sprintf(fore ? target[area].fore : target[area].back,
			"%d;%d;%d",rgb[0],rgb[1],rgb[2]);
		return 1;
	}
	return 0;
}

static void free_enter_rules(struct enter_rule *head)
{
	while (head)
	{
		struct enter_rule *next=head->next;
		free(head);
		head=next;
	}
}

/* Parse each candidate in isolation. NULL installs the built-in defaults.
 * Return 1 on success, 0 if missing, -1 if invalid or inaccessible. */
static int try_config(const char *path)
{
	FILE *fp;
	char line[4096], *key, *value, *end, *p;
	int valid=0,disable=0,custom=0,is_external;
	struct color_pair fresh[C_COUNT]={0};
	struct enter_rule *rules=NULL;
	struct file_tool new_view={"",1}, new_edit={"",1}, *tool;
	enum { CFG_NONE, CFG_ENTER, CFG_SPLASH, CFG_COLORS, CFG_VIEW, CFG_EDIT }
		section=CFG_NONE;
	enum enter_action action;
	struct enter_rule *rule;

	fp=path ? fopen(path,"r") : NULL;
	if (path && !fp) return errno==ENOENT ? 0 : -1;

	while (fp && fgets(line,sizeof line,fp))
	{
		if (!strchr(line,'\n') && !feof(fp))
			goto invalid;

		key=trim_config(line);
		if (!*key || *key=='!' || *key==';') continue;
		if (*key=='[')
		{
			key[strcspn(key,"!;")]='\0';
			str_toupper(trim_config(key));
			if (!strcmp(key,"[ENTER]")) section=CFG_ENTER;
			else if (!strcmp(key,"[VIEW]")) section=CFG_VIEW;
			else if (!strcmp(key,"[EDIT]")) section=CFG_EDIT;
			else if (!strcmp(key,"[SPLASHSCREEN]")) section=CFG_SPLASH;
			else if (!strcmp(key,"[COLORS]"))
			{
				section=CFG_COLORS;
				valid=1; /* An empty palette explicitly selects terminal colors. */
			}
			else goto invalid;
			continue;
		}
		if (section==CFG_NONE || !(value=strchr(key,'='))) goto invalid;
		*value++='\0';
		key=trim_config(key);
		str_toupper(key);
		tool=section==CFG_VIEW ? &new_view : section==CFG_EDIT ? &new_edit : NULL;

		is_external=tool && !strcmp(key,"EXTERNAL");
		value=config_value(value,is_external);
		if (!value) goto invalid;
		valid=1;
		if (is_external)
		{
			strcpy(tool->external,value);
			continue;
		}

		if (section==CFG_COLORS)
		{
			if (!set_color(fresh,key,value)) goto invalid;
			custom=1;
			continue;
		}

		if (tool || section==CFG_SPLASH)
		{
			int *flag=tool ? &tool->pause_after : &disable;
			if (strcmp(key,tool ? "PAUSEAFTER" : "DISABLE")) goto invalid;
			if (!strcmp(value,"YES") || !strcmp(value,"TRUE")) *flag=1;
			else if (!strcmp(value,"NO") || !strcmp(value,"FALSE")) *flag=0;
			else goto invalid;
			continue;
		}

		if (!strcmp(key,"EXEC")) action=ENTER_EXEC;
		else if (!strcmp(key,"VIEW")) action=ENTER_VIEW;
		else if (!strcmp(key,"EDIT")) action=ENTER_EDIT;
		else goto invalid;

		if (*value=='(')
		{
			end=value+strlen(value)-1;
			if (*end!=')') goto invalid;
			*end='\0';
			value++;
		}
		else if (strchr(value,',')) goto invalid;

		/* Reject the entire file if any type is empty or invalid. */
		if (!*value || *value==',' || strstr(value,",,")) goto invalid;
		p=value+strspn(value,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_$-,");
		if (*p || p[-1]==',') goto invalid;

		for (p=strtok(value,","); p; p=strtok(NULL,","))
		{
			rule=malloc(sizeof *rule+strlen(p)+1);
			if (!rule) goto invalid;
			rule->type=(char *)(rule+1);
			strcpy(rule->type,p);
			rule->action=action;
			rule->next=rules;
			rules=rule;
		}
	}
	if (fp)
	{
		if (ferror(fp) || !valid) goto invalid;
		if (fclose(fp)!=0) goto rejected;
	}

	free_enter_rules(enter_rules);
	enter_rules=rules;
	splash_disabled=disable;
	viewer=new_view;
	editor=new_edit;
	memcpy(palette,fresh,sizeof palette);
	colors_enabled=custom;
	return 1;

invalid:
	fclose(fp);
rejected:
	free_enter_rules(rules);
	return -1;
}

/* Use the normal file logical search order, including the group table.
 * Translate explicitly so an undefined name cannot open a local file. */
static void config_warning(const char *path);

static int read_config(int startup)
{
	$DESCRIPTOR(table,"LNM$FILE_DEV");
	$DESCRIPTOR(name,VFM_CONF_LOGICAL);
	char path[4096];
	unsigned short len=0;
	struct {
		unsigned short size,code;
		char *buffer;
		unsigned short *length;
		int end;
	} item={sizeof(path)-1,LNM$_STRING,path,&len,0};
	int result=try_config(VFM_CONF_FILE);

	int status;

	if (result==1) return 1;
	if (result<0) config_warning(VFM_CONF_FILE);

	status=SYS$TRNLNM(&LNM$M_CASE_BLIND,&table,&name,0,&item);
	if (status!=SS$_NOLOGNAM)
	{
		if (status!=SS$_NORMAL || !len) config_warning(VFM_CONF_LOGICAL);
		else
		{
			path[len]='\0';
			if (try_config(path)==1) return 1;
			config_warning(path);
		}
	}
	else if (result==0) return try_config(NULL);

	/* After an error keep the active settings on Ctrl+R. */
	if (startup) try_config(NULL);
	return 0;
}

static enum enter_action lookup_action(const char *type)
{
	const struct enter_rule *rule;
	const char *suffix;
	size_t len;
	int image;

	if (*type=='.') type++;
	len=strlen(type);
	if (!len) return ENTER_NONE;
	suffix=len>3 ? type+len-3 : type;
	image=!strcmp(suffix,"EXE") || !strcmp(suffix,"SYS") ||
	      !strcmp(suffix,"STB") || !strcmp(suffix,"DSF");

	for (rule=enter_rules; rule; rule=rule->next)
	{
		/* Only EXEC image types allow a suffix match. */
		if (image && rule->action==ENTER_EXEC &&
		    (!strcmp(rule->type,suffix) || !strcmp(rule->type,type)))
			return ENTER_RUN;
		if (!strcmp(rule->type,type)) return rule->action;
	}
	return ENTER_NONE;
}

/* SMG owns the text, positions and dialogs. At the main input prompt,
 * repaint configured spans with true color. Each QIO saves and restores
 * the cursor and terminal attributes; never put escapes in SMG strings. */
static unsigned short color_chan;
static char color_buf[2048];
static int color_used;

static void flush_colors(void)
{
	unsigned short iosb[4]={0};
	int status;

	if (!color_used) return;
	memcpy(color_buf+color_used,"\033[0m\0338",6);
	color_used+=6;
	PERF(perf.bytes+=color_used; perf.writes++);
	status=SYS$QIOW(0,color_chan,IO$_WRITEVBLK|IO$M_NOFORMAT,
			iosb,0,0,color_buf,color_used,0,0,0,0);
	color_used=0;
	if (!(status&1) || !(iosb[0]&1)) colors_enabled=0;
}

static int has_color(int area)
{
	return palette[area].back[0] || palette[area].fore[0];
}

static void paint_span(int area,int row,int col,const char *text,int len,int bold,int invert)
{
	const char *fore=palette[area].fore, *back=palette[area].back;
	int i,n,reverse;
	unsigned char ch;

	if (!has_color(area)) return;
	reverse=(area==C_TOP || area==C_SELECT || area==C_PROMPT ||
		area==C_BOTTOM_FN || area==C_POPUP) && (!*fore || !*back);
	while (len>0 && colors_enabled)
	{
		n=len>1500 ? 1500 : len;
		if (color_used+n+128>sizeof color_buf) flush_colors();
		if (!colors_enabled) return;
		if (!color_used)
		{
			memcpy(color_buf,"\0337\033(B",5);
			color_used=5;
		}
		color_used+=sprintf(color_buf+color_used,"\033[%d;%dH\033[0%s%s",
					row,col,bold ? ";1" : "",(reverse!=invert) ? ";7" : "");
		if (*fore) color_used+=sprintf(color_buf+color_used,
				";%d;2;%s",reverse ? 48 : 38,fore);
		if (*back) color_used+=sprintf(color_buf+color_used,
				";%d;2;%s",reverse ? 38 : 48,back);
		color_buf[color_used++]='m';
		for (i=0;i<n;i++)
		{
			ch=text ? (unsigned char)*text++ : ' ';
			/* Display data must not introduce terminal control codes. */
			color_buf[color_used++]=(ch<32 || (ch>=127 && ch<160)) ? ' ' : ch;
		}
		col+=n;
		len-=n;
	}
}

static void color_span(int area,int row,int col,const char *text,int len,int bold)
{
	paint_span(area,row,col,text,len,bold,0);
}

static void color_line(int id,int line,int width,int area,int row,int col)
{
	static char text[MAX_COMM_LEN];
	struct dsc$descriptor_s desc={0,DSC$K_DTYPE_T,DSC$K_CLASS_S};
	int bold;

	if (!has_color(area) || width<=0 || width>sizeof text) return;
	desc.dsc$w_length=width;
	desc.dsc$a_pointer=text;
	memset(text,' ',width);
	if (!(SMG$READ_FROM_DISPLAY(&id,&desc,0,&line)&1)) return;
	bold=area==C_TOP || ((area==C_SELECT || area==C_MAIN || area==C_INS) && text[0]=='*');
	color_span(area,row,col,text,width,bold);
}

/* Keep transient detail data out of the structures saved in Vfm$env.dat. */
struct detail_entry {
	unsigned int blocks;
	unsigned short protection;
	unsigned char has_acl;
	unsigned int open_status,open_stv;
	unsigned int uic;
	char owner[32];
	int position;
};
struct detail_panel {
	int order[MAX_DIR_FQUA],start[MAX_DIR_FQUA+1];
	int key,direction;
	char sort_dir[3200];
	struct detail_entry item[MAX_DIR_FQUA+1];
	int ready,top,count,unknown,owner_width;
	unsigned long long total;
};
static struct detail_panel details[2];
static int paired_lists; /* Same snapshot and index order, independent selections. */

static void sort_panel(int panel,int key);
static void draw_details(int panel);
static void move_detail(int panel,int direction,int page,int jump);
static void detail_bar(int panel,int on);
static void detail_units(void);

/* Find the entry covering a zero-based physical row (including wraps). */
static int detail_index(int panel,int row)
{
	int *list=details[panel].start;
	int lo=0,hi=cur_dir_parms[panel].dir_fqua+1,mid;
	if (row<0 || row>=list[hi]) return -1;
	while (hi-lo>1)
	{
		mid=(lo+hi)/2;
		if (list[mid]<=row) lo=mid;
		else hi=mid;
	}
	return lo;
}

static void color_panel_line(int panel,int part,int line)
{
	int area=part==0 ? C_TOP : C_MAIN;
	int index=cur_dir_parms[panel].dir_cpos-cur_dir_parms[panel].dir_wpos+line;

	if (pan_orient && part==1)
	{
		index=detail_index(panel,details[panel].top+line-1);
		if (index>=0) index=details[panel].order[index];
	}

	/* The cursor takes precedence over a persistent Insert mark. */
	if (part==1 && has_color(C_INS) && index>=0 &&
	    index<=cur_dir_parms[panel].dir_fqua && cur_dir_cont[panel][index] &&
	    cur_dir_cont[panel][index]->file_selp=='*') area=C_INS;

	if (part==1 && panel==oper_dir &&
	    (pan_orient ? index==cur_dir_parms[panel].dir_cpos :
	     line==cur_dir_parms[panel].dir_wpos)) area=C_SELECT;
	color_line(cur_dir_w[panel][part].disp_id,line,
		   cur_dir_w[panel][part].col_qua,area,
		   cur_dir_w[panel][part].s_row+line-1,cur_dir_w[panel][part].s_col);
}

static int begin_colors(void)
{
	$DESCRIPTOR(device,"SYS$COMMAND");

	if (!colors_enabled) return 0;
	if (!color_chan && !(SYS$ASSIGN(&device,&color_chan,0,0)&1))
	{
		colors_enabled=0;
		return 0;
	}
	SMG$FLUSH_BUFFER(&pstb_id);
	return 1;
}

/* Popup coordinates refer to the interior. Leave SMG borders alone. */
static void color_popup(int id,int row,int col,int height,int width)
{
	int i;

	if (!has_color(C_POPUP) || !begin_colors()) return;
	for (i=1;i<=height;i++)
		color_line(id,i,width,C_POPUP,row+i-1,col);
	flush_colors();
}

/* cre_paste_filew puts a 74-column field in row 2 of a 76-column box. */
static void color_file_line(int id,int line)
{
	int row=(term_row_qua-4)/2+line-1;
	int col=(term_col_qua-76)/2+1;
	int field=(line==2);

	if (!has_color(C_POPUP) || !begin_colors()) return;
	color_line(id,field ? 1 : line,field ? 74 : 76,C_POPUP,row,col+field);
	flush_colors();
}

static void color_screen(int key,int old_row)
{
	int i,d,col,width,row=cur_dir_parms[oper_dir].dir_wpos;
	int prompt_len=strlen(comm_prompt);

	PERF_TIMER
	if (!begin_colors()) return;
	PERF_START();

	/* Normal cursor movement changes two file rows and the status. */
	if (!pan_orient && (key==SMG$K_TRM_UP || key==SMG$K_TRM_DOWN) && old_row!=row)
	{
		color_panel_line(oper_dir,1,old_row);
		color_panel_line(oper_dir,1,row);
		color_panel_line(oper_dir,2,1);
		flush_colors();
		PERF_STOP(paint);
		return;
	}

	/* A negative key denotes editing in the command line alone. */
	if (key>=0)
	{
		for (d=0;d<2;d++)
		{
			if (single_panel() && d!=oper_dir) continue;
			color_panel_line(d,0,1);
			for (i=1;i<=cur_dir_w[d][1].row_qua;i++)
				color_panel_line(d,1,i);
			color_panel_line(d,2,1);
		}
		color_span(C_PROMPT,term_row_qua-1,1,comm_prompt,prompt_len-1,0);
		color_span(C_CLI,term_row_qua-1,prompt_len,NULL,1,0);
		col=(term_col_qua-80)/2+1;
		color_span(C_BOTTOM,term_row_qua,1,NULL,col-1,0);
		for (i=27;i<=46;i++)
		{
			width=strlen(vtfm_bgt[i]);
			color_span(i%2 ? C_BOTTOM_FN : C_BOTTOM,term_row_qua,
				   col,vtfm_bgt[i],width,0);
			col+=width;
		}
		color_span(C_BOTTOM,term_row_qua,col,NULL,term_col_qua-col+1,0);
	}
	color_line(comm_w,1,comm_w_cq,C_CLI,term_row_qua-1,prompt_len+1);
	flush_colors();
	PERF_STOP(paint);
}

/* Keep the most recent occurrence first. The editable line is separate. */
static void remember_command(char *line)
{
	int i;
	size_t len;
	char *entry;

	line+=strspn(line," \t");
	len=strlen(line);
	while (len && strchr(" \t\r\n",line[len-1])) len--;
	if (!len || len>MAX_COMM_LEN-2) return; /* room for DCL '$' and NUL */
	line[len]='\0';

	for (i=0;i<comm_stack_qua;i++)
		if (!strcmp(history[i],line)) break;
	if (i<comm_stack_qua)
		entry=history[i];
	else
	{
		entry=malloc(len+1);
		if (!entry) { insmem_exit(); return; }
		strcpy(entry,line);
		if (i==MAX_COMM_QUA)
			free(history[--i]);
		else
			comm_stack_qua++;
	}
	if (i) memmove(history+1,history,i*sizeof history[0]);
	history[0]=entry;
}

static void read_history_file(FILE *fp)
{
	char line[MAX_COMM_LEN+2];
	int c;

	while (fgets(line,sizeof line,fp))
	{
		if (!strchr(line,'\n') && !feof(fp))
		{
			while ((c=fgetc(fp))!=EOF && c!='\n') ;
			continue;
		}
		remember_command(line);
	}
}

/* Collect version numbers before opening or removing anything. A bitmap
 * covers ;1 through ;32767, including gaps, in numeric order. */
static int history_files(int erase)
{
	unsigned char versions[4096]={0};
	int context=0,status,v,failed=0;
	char name[sizeof VFM_HISTORY_FILE+8],digits[6];
	const char *p,*end;
	FILE *fp;

	cre_s_str_desc(VFM_HISTORY_FILE ";*");
	while ((status=LIB$FIND_FILE(&s_str_desc,&d_str_desc,&context,
				    0,0,0,&LIB$M_FIL_LONG_NAMES))==RMS$_NORMAL)
	{
		end=d_str_desc.dsc$a_pointer+d_str_desc.dsc$w_length;
		p=end;
		while (p>d_str_desc.dsc$a_pointer && p[-1]>='0' && p[-1]<='9') p--;
		if (p==end || p==d_str_desc.dsc$a_pointer || p[-1]!=';' ||
		    end-p>5) continue;
		memcpy(digits,p,end-p);
		digits[end-p]='\0';
		v=atoi(digits);
		if (v>0 && v<=32767) versions[v/8]|=1u<<(v%8);
	}
	LIB$FIND_FILE_END(&context);
	if (status!=RMS$_NMF && status!=RMS$_FNF) failed=1;

	for (v=1;v<=32767;v++)
	{
		if (!(versions[v/8] & (1u<<(v%8)))) continue;
		sprintf(name,"%s;%d",VFM_HISTORY_FILE,v);
		if (erase)
		{
			if (remove(name)!=0) failed=1;
		}
		else if ((fp=fopen(name,"r"))!=NULL)
		{
			read_history_file(fp);
			fclose(fp);
		}
	}
	return !failed;
}

/* Use plain SMG even if the configured palette is unreadable. */
static void config_warning(const char *path)
{
	int id,row=(term_row_qua-5)/2+1,col=(term_col_qua-72)/2+1;
	char name[69];
	size_t n=strlen(path),i;

	if (n>68) sprintf(name,"...%s",path+n-65);
	else strcpy(name,path);
	for (i=0;name[i];i++)
		if ((unsigned char)name[i]<32 || (unsigned char)name[i]==127) name[i]=' ';

	PERF(perf_start=0); /* Exclude waiting for acknowledgement. */
	SMG$CREATE_VIRTUAL_DISPLAY(&5,&72,&id,&SMG$M_BORDER,&SMG$M_REVERSE);
	cre_s_str_desc("Configuration file invalid or unavailable");
	SMG$PUT_CHARS(&id,&s_str_desc,&2,&3);
	cre_s_str_desc(name);
	SMG$PUT_CHARS(&id,&s_str_desc,&4,&3);
	disp_w_label(id,vtfm_bgt[8],SMG$K_BOTTOM,2);
	SMG$PASTE_VIRTUAL_DISPLAY(&id,&pstb_id,&row,&col);
	SMG$FLUSH_BUFFER(&pstb_id);
	SMG$READ_KEYSTROKE(&keyb_id,&key_pr);
	SMG$DELETE_VIRTUAL_DISPLAY(&id);
}

static void history_message(char *text)
{
	int id;

	disp_mess(&id,vtfm_bgt[8],text,(term_row_qua-4)/2+3,
		  str_centr_pos(term_col_qua,text)-1);
	SMG$READ_KEYSTROKE(&keyb_id,&key_pr);
	SMG$DELETE_VIRTUAL_DISPLAY(&id);
}

static int confirm_history(char *question)
{
	int id;

	cok_handler(&id,"",question,(term_row_qua-6)/2,
		    str_centr_pos(term_col_qua,question)-1,0);
	SMG$DELETE_VIRTUAL_DISPLAY(&id);
	return key_pr==SMG$K_TRM_CR;
}

static void save_history(void)
{
	FILE *fp;
	int i,ok=1;

	if (!comm_stack_qua) return;
	if (!confirm_history("Do you want to save the history buffer to " VFM_HISTORY_FILE "?"))
		return;
	/* No explicit version: RMS allocates the next one for each F11. */
	fp=fopen(VFM_HISTORY_FILE,"w","shr=nil","rfm=stmlf","rat=cr","mrs=0");
	if (!fp)
	{
		history_message("Cannot create SYS$LOGIN:Vfm$history.dat");
		return;
	}
	for (i=comm_stack_qua-1;i>=0;i--)
		if (fprintf(fp,"%s\n",history[i])<0)
		{
			ok=0;
			break;
		}
	if (fclose(fp)!=0 || !ok)
		history_message("Incomplete write to SYS$LOGIN:Vfm$history.dat");
	restore_dir_cont(oper_dir,"",1);
}

static void erase_history_files(void)
{
	if (!confirm_history("Delete all saved versions of Vfm$history.dat?")) return;
	if (!history_files(1))
		history_message("Some history files could not be deleted.");
	restore_dir_cont(oper_dir,"",1);
}

/* A one-cell SMG overlay leaves the original border intact underneath.
 * TT_PAGE is a byte. Keep all display state out of Vfm$env.dat. */
static unsigned char clipped[2][MAX_DIR_FQUA],edge_dirty[2];
static int edge_id[2][256],header_edge_id[2],header_clipped[2];

static void set_edge(int *id,int row,int col,int show)
{
	$DESCRIPTOR(marker,">");

	if (show)
	{
		if (*id) return;
		if (!(SMG$CREATE_VIRTUAL_DISPLAY(&1,&1,id,&NO_BORDER,&SMG$M_NORMAL)&1))
		{
			*id=0;
			return;
		}
		SMG$PUT_CHARS(id,&marker,&1,&1);
		if (SMG$PASTE_VIRTUAL_DISPLAY(id,&pstb_id,&row,&col)&1) return;
	}
	if (*id)
	{
		SMG$DELETE_VIRTUAL_DISPLAY(id);
		*id=0;
	}
}

static void update_edges(int clear)
{
	int p,r,i,col;

	for (p=0;p<2;p++)
	{
		if (!clear && !edge_dirty[p]) continue;
		edge_dirty[p]=0;
		set_edge(&header_edge_id[p],cur_dir_w[p][0].s_row,
			 cur_dir_w[p][0].s_col+cur_dir_w[p][0].col_qua,
			 !clear && header_clipped[p] && (!single_panel() || p==oper_dir));
		if (pan_orient) continue;

		col=cur_dir_w[p][1].s_col+cur_dir_w[p][1].col_qua;
		i=cur_dir_parms[p].dir_cpos-cur_dir_parms[p].dir_wpos+1;
		for (r=0;r<cur_dir_w[p][1].row_qua && r<256;r++,i++)
			set_edge(&edge_id[p][r],cur_dir_w[p][1].s_row+r,col,
				 !clear && i>=0 && i<=cur_dir_parms[p].dir_fqua && clipped[p][i]);
	}
}

int main(void)
{
	int paint_key,old_row;

	start_session();
	if (!pan_orient) update_edges(0);
	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
	if (colors_enabled) color_screen(0,0);
	PERF(perf_finish());

	do
	{
		SMG$READ_KEYSTROKE(&keyb_id,&key_pr);
		if (key_pr==19 || key_pr==17) continue; /* Ignore Ctrl+S and Ctrl+Q. */
		PERF(perf_begin(perf_key(key_pr)));
		paint_key=key_pr;
		old_row=cur_dir_parms[oper_dir].dir_wpos;

		switch (key_pr)
		{
			case	SMG$K_TRM_HT:
					chg_oper_dir();
					break;
			case	SMG$K_TRM_UP:
					prev_dir_file(oper_dir);
					break;
			case	SMG$K_TRM_DOWN:
					next_dir_file(oper_dir);
					break;
			case	SMG$K_TRM_PREV_SCREEN:
					prev_dir_page(oper_dir,0);
					break;
			case	SMG$K_TRM_NEXT_SCREEN:
					next_dir_page(oper_dir,0);
					break;
			case	SMG$K_TRM_INSERT_HERE:
					set_file_selp(oper_dir);
					break;
			case	SMG$K_TRM_SELECT:
					un_sel_files(oper_dir,1);
					break;
			case	SMG$K_TRM_REMOVE:
					un_sel_files(oper_dir,0);
					break;
			case	SMG$K_TRM_FIND:
					find_files(oper_dir);
					break;
			case	SMG$K_TRM_CTRLB:
					fsm_unit++; fsm_unit%=2;
					if (pan_orient) detail_units();
					else
					{
						disp_file_stat(0);
						disp_file_stat(1);
					}
					break;
			case	SMG$K_TRM_CR:
					cr_key_handler(oper_dir);
					break;
			case	1: /* Ctrl+A */
					if (pan_orient) toggle_full_panel();
					break;
			case	12: /* Ctrl+L */
					goto_dir(oper_dir,"SYS$LOGIN");
					break;
			case	31: /* Ctrl+_ */
					sync_other_panel();
					break;
			case	SMG$K_TRM_CTRLR:
					read_config(0);
					restore_dir_cont(oper_dir,"",1);
					refresh_screen();
					break;
			case	SMG$K_TRM_CTRLW:
					rotate_dir_w(1);
					break;
			case	SMG$K_TRM_F11:
					save_history();
					break;
			case	SMG$K_TRM_F12:
					pf1_key_handler(oper_dir);
					break;
			case	SMG$K_TRM_F1:
					spawn_proc(oper_dir,0);
					break;
			case	SMG$K_TRM_F2:
					goto_dir(oper_dir,NULL);
					break;
			case	SMG$K_TRM_F3:
					view_file(oper_dir);
					break;
			case	SMG$K_TRM_F4:
					edit_file(oper_dir);
					break;
			case	SMG$K_TRM_F5:
					copy_renmov_files(oper_dir,0);
					break;
			case	SMG$K_TRM_F6:
					copy_renmov_files(oper_dir,1);
					break;
			case	SMG$K_TRM_F7:
					make_dir(oper_dir);
					break;
			case	SMG$K_TRM_F8:
					delete_files(oper_dir);
					break;
			case	SMG$K_TRM_F9:
					fkey_desc(22);
					break;
			case	SMG$K_TRM_F10:
					end_session();
					break;
			default:
					comm_handler(oper_dir);
					paint_key=-1;
		}

		if (edge_dirty[0] || edge_dirty[1]) update_edges(0);
		SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		if (colors_enabled) color_screen(paint_key,old_row);
		PERF(perf_finish());
	}
	while (1 == 1);
}

void pf1_key_handler(dir_sw)
int	dir_sw;
{
	SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

	switch (key_pr)
	{
		case 'N': case 'n':
		case 'D': case 'd':
		case 'S': case 's':
		case 'U': case 'u':
				sort_panel(dir_sw,toupper(key_pr));
				break;
		case	SMG$K_TRM_F11:
				erase_history_files();
				break;
		case	SMG$K_TRM_PREV_SCREEN:
				PERF(perf_begin("First"));
				prev_dir_page(dir_sw,1);
				break;
		case	SMG$K_TRM_NEXT_SCREEN:
				PERF(perf_begin("Last"));
				next_dir_page(dir_sw,1);
	}
}

int str_centr_pos(area_width,text_str)
char	*text_str;		/* \0-terminated string */
int	area_width;
{
	int	l;

	l=strlen(text_str);

	if (l > area_width) l=area_width;

	l=area_width-l;

	return (1+(l-l%2)/2);
}

void get_sysmsg(cond_code,msg_text)
char	*msg_text;		/* \0-terminated string */
int	cond_code;
{
	short	l;

	char	msg_buff[1000],
		msg_info[4];

	$DESCRIPTOR(msg_desc,msg_buff);

	SYS$GETMSG(cond_code,&l,&msg_desc,1,msg_info);

	msg_buff[0]=toupper(msg_buff[0]);
	msg_buff[l]='\0';

	strcpy(msg_text,msg_buff);
}

/* Accept one native file specification, not additional DCL arguments. */
static int external_file_arg(const char *p)
{
	if (!*p) return 0;
	for (; *p; p++)
	{
		if (*p=='^')
		{
			if (!p[1] || (unsigned char)p[1]<32) return 0;
			p++;
		}
		else if (*p==';')
		{
			p++;
			if (*p=='-') p++;
			return p[strspn(p,"0123456789")]=='\0';
		}
		else if ((unsigned char)*p<=32 || strchr("\"'&!|<>/(),@=",*p))
			return 0;
	}
	return 1;
}

static void invoke_file_tool(const struct file_tool *tool,const char *file_spec,
			     int recover)
{
	int status,completion=SS$_NORMAL,tpu_status;
	char command[MAX_COMM_LEN],message[1000];
	struct dsc$descriptor_s desc;
	int external=tool->external[0]!=0;

	if (external)
	{
		if (strlen(tool->external)+strlen(file_spec)+3>sizeof command ||
		    !external_file_arg(file_spec))
		{
			printf("\nInvalid file argument or command too long.\n");
			goto pause;
		}
		sprintf(command,"$%s %s",tool->external,file_spec);
	}
	else
		sprintf(command,"%s%s%s",vtfm_bgt[119],
			tool==&viewer ? vtfm_bgt[120] : recover ? vtfm_bgt[121] : " ",
			file_spec);

	cre_s_str_desc(command);
	desc=s_str_desc;
	if (external)
	{
		fflush(stdout);
		status=LIB$SPAWN(&desc,0,0,0,0,0,&completion);
		if (status&1) status=completion;
	}
	else
		status=TPU$TPU(&desc);

#ifdef NAML
	SYS$SET_PROCESS_PROPERTIESW(0,0,0,
			PPROP$C_PARSE_STYLE_TEMP,PARSE_STYLE$C_EXTENDED,0);
#endif

	INST_LAT_FONT;
	tpu_status=status & 0x0FFFFFFF;
	if (external ? !(status&1) :
	    (tpu_status!=TPU$_SUCCESS && tpu_status!=TPU$_EXITING &&
	     tpu_status!=TPU$_QUITTING))
	{
		get_sysmsg(status,message);
		printf("\n%s\n",message);
	}

pause:
	set_term_pasthru(1);
	if (tool->pause_after)
	{
		PAK_MESS;
		fflush(stdout);
		SMG$READ_KEYSTROKE(&keyb_id,&key_pr);
	}
}

/* PASTHRU alone still lets the terminal driver stop output on Ctrl+S.
 * Save just the bits Vfm owns, from the first successful SENSEMODE. */
void set_term_pasthru(term_pt_sw)
int	term_pt_sw;
{
	static unsigned int saved_sync,saved_pasthru;
	static int saved=0;
	const unsigned int sync_mask=TT$M_TTSYNC | TT$M_READSYNC;
	unsigned int mode[3];
	unsigned short term_chan,term_iosb[4];
	int status;

	cre_s_str_desc("SYS$COMMAND");
	if (!(SYS$ASSIGN(&s_str_desc,&term_chan,0,0)&1)) return;

	status=SYS$QIOW(0,term_chan,IO$_SENSEMODE,term_iosb,0,0,
			mode,sizeof mode,0,0,0,0);
	if ((status&1) && (term_iosb[0]&1))
	{
		/* Longword 1 includes basic flags and page length, 2 extended flags. */
		if (!saved)
		{
			saved_sync=mode[1]&sync_mask;
			saved_pasthru=mode[2]&TT2$M_PASTHRU;
			saved=1;
		}
		mode[1]=(mode[1]&~sync_mask) | (term_pt_sw ? 0 : saved_sync);
		mode[2]=(mode[2]&~TT2$M_PASTHRU) |
			(term_pt_sw ? TT2$M_PASTHRU : saved_pasthru);
		SYS$QIOW(0,term_chan,IO$_SETMODE,term_iosb,0,0,
			mode,sizeof mode,0,0,0,0);
	}
	SYS$DASSGN(term_chan);
}

void get_term_row_col()
{
	cre_s_str_desc("SYS$COMMAND");
	LIB$GETDVI(&DVI$_TT_PAGE,0,&s_str_desc,&prev_term_rq);
	LIB$GETDVI(&DVI$_DEVBUFSIZ,0,&s_str_desc,&prev_term_cq);

	term_row_qua=prev_term_rq;
	term_col_qua=prev_term_cq;

	if (term_row_qua < 24) term_row_qua=24;
	if (term_col_qua < 80) term_col_qua=80;

	term_row_qua=term_row_qua-(term_row_qua%2);
	term_col_qua=term_col_qua-(term_col_qua%2);

		/* Left panel, Dir window */

	cur_dir_w[0][0].row_qua=1;
	cur_dir_w[0][0].col_qua=(term_col_qua/2)-2;
	cur_dir_w[0][0].s_row=1;
	cur_dir_w[0][0].s_col=2;

		/* Left panel, Files spec window */

	cur_dir_w[0][1].row_qua=term_row_qua-6;
	cur_dir_w[0][1].col_qua=(term_col_qua/2)-2;
	cur_dir_w[0][1].s_row=2;
	cur_dir_w[0][1].s_col=2;

		/* Left panel, File info window */

	cur_dir_w[0][2].row_qua=1;
	cur_dir_w[0][2].col_qua=(term_col_qua/2)-2;
	cur_dir_w[0][2].s_row=term_row_qua-3;
	cur_dir_w[0][2].s_col=2;

		/* Right panel, Dir window */

	cur_dir_w[1][0].row_qua=1;
	cur_dir_w[1][0].col_qua=(term_col_qua/2)-2;
	cur_dir_w[1][0].s_row=1;
	cur_dir_w[1][0].s_col=(term_col_qua/2)+2;

		/* Right panel, Files spec window */

	cur_dir_w[1][1].row_qua=term_row_qua-6;
	cur_dir_w[1][1].col_qua=(term_col_qua/2)-2;
	cur_dir_w[1][1].s_row=2;
	cur_dir_w[1][1].s_col=(term_col_qua/2)+2;

		/* Right panel, File info window */

	cur_dir_w[1][2].row_qua=1;
	cur_dir_w[1][2].col_qua=(term_col_qua/2)-2;
	cur_dir_w[1][2].s_row=term_row_qua-3;
	cur_dir_w[1][2].s_col=(term_col_qua/2)+2;

		/* Top panel, Dir window */

	cur_dir_w[2][0].row_qua=1;
	cur_dir_w[2][0].col_qua=term_col_qua-2;
	cur_dir_w[2][0].s_row=1;
	cur_dir_w[2][0].s_col=2;

		/* Top panel, Files spec window */

	cur_dir_w[2][1].row_qua=((term_row_qua-2)/2)-4;
	cur_dir_w[2][1].col_qua=term_col_qua-2;
	cur_dir_w[2][1].s_row=2;
	cur_dir_w[2][1].s_col=2;

		/* Top panel, File info window */

	cur_dir_w[2][2].row_qua=1;
	cur_dir_w[2][2].col_qua=term_col_qua-2;
	cur_dir_w[2][2].s_row=((term_row_qua-2)/2)-1;
	cur_dir_w[2][2].s_col=2;

		/* Bottom panel, Dir window */

	cur_dir_w[3][0].row_qua=1;
	cur_dir_w[3][0].col_qua=term_col_qua-2;
	cur_dir_w[3][0].s_row=((term_row_qua-2)/2)+1;
	cur_dir_w[3][0].s_col=2;

		/* Bottom panel, Files spec window */

	cur_dir_w[3][1].row_qua=((term_row_qua-2)/2)-4;
	cur_dir_w[3][1].col_qua=term_col_qua-2;
	cur_dir_w[3][1].s_row=((term_row_qua-2)/2)+2;
	cur_dir_w[3][1].s_col=2;

		/* Bottom panel, File info window */

	cur_dir_w[3][2].row_qua=1;
	cur_dir_w[3][2].col_qua=term_col_qua-2;
	cur_dir_w[3][2].s_row=term_row_qua-3;
	cur_dir_w[3][2].s_col=2;
}

void set_term_row_col()
{
	short	term_chan,
		term_iosb[4];

	struct	term_chars
		{
		unsigned char	class_type[2];
		unsigned short	page_width;
		unsigned char	basic_chars[3];
		unsigned char	page_length;
		unsigned long	extend_chars;
		};

	struct	term_chars term_chars_buff;

	cre_s_str_desc("SYS$COMMAND");
	SYS$ASSIGN(&s_str_desc,&term_chan,0,0);

	SYS$QIOW(0,term_chan,IO$_SENSEMODE,&term_iosb,0,0,
			&term_chars_buff,sizeof(term_chars_buff),0,0,0,0);

	term_chars_buff.page_length=term_row_qua;
	term_chars_buff.page_width=term_col_qua;

	SYS$QIOW(0,term_chan,IO$_SETMODE,&term_iosb,0,0,
			&term_chars_buff,sizeof(term_chars_buff),0,0,0,0);

	SYS$DASSGN(term_chan);

	printf("\033[H\033[J\033[%d*|\033[%d$|",term_row_qua,term_col_qua);
}

void clear_terminal()
{
	SMG$DELETE_PASTEBOARD(&pstb_id);
	SMG$DELETE_VIRTUAL_KEYBOARD(&keyb_id);

	term_row_qua=prev_term_rq;
	term_col_qua=prev_term_cq;

	set_term_pasthru(0);
	set_term_row_col();
}

void insmem_exit()
{
	clear_terminal();
	printf("Insufficient virtual memory\n");

	exit(0);
}

void alloc_dir_memory(dir_type,dir_sw,dir_pos)
int	dir_type,	/* 1 - cur_dir_cont, 0 - ord_dir_file */
	dir_sw,
	dir_pos;
{
	struct	tag_dir_cont	*dir_cont_p;

	if (dir_cont_p=malloc(sizeof(struct tag_dir_cont)))
	{
		if (dir_type)
			cur_dir_cont[dir_sw][dir_pos]=dir_cont_p;
		else
			ord_dir_file[dir_pos]=dir_cont_p;
	}
	else
		insmem_exit();
}

void dup_dir_cont(dir_sw)
int	dir_sw;
{
	int	i,
		alt_dir;

	PERF_TIMER
	PERF_START();
	alt_dir=(dir_sw+1)%2;

	details[alt_dir].ready=0;
	for (i=0; i <= cur_dir_parms[dir_sw].dir_fqua; i++)
	{
		alloc_dir_memory(1,alt_dir,i);

		memcpy(cur_dir_cont[alt_dir][i],
				cur_dir_cont[dir_sw][i],
					sizeof(struct tag_dir_cont));
		cur_dir_cont[alt_dir][i]->file_selp=' ';
	}
	paired_lists=1;
	cur_dir_parms[alt_dir].dir_fqua=cur_dir_parms[dir_sw].dir_fqua;
	cur_dir_parms[alt_dir].ord_fqua=cur_dir_parms[dir_sw].ord_fqua;
	cur_dir_parms[alt_dir].sel_fqua=0;
	PERF_STOP(copy[alt_dir]);
	PERF(perf.copied[alt_dir]+=perf_files(dir_sw));
}

/* Ctrl+_ copies the visible directory snapshot, including its mask. */
static void sync_other_panel(void)
{
	int target=1-oper_dir;
	struct tag_dir_parms *p=&cur_dir_parms[target];

	free_dir_memory(1,target);
	strcpy(p->dir_spec,cur_dir_parms[oper_dir].dir_spec);
	strcpy(p->find_spec,cur_dir_parms[oper_dir].find_spec);
	p->dir_cpos=0;
	p->dir_wpos=1;
	dup_dir_cont(oper_dir);
	if (!single_panel())
	{
		erase_dir_w(target);
		disp_dir_cont(target);
	}
}

/* Read SET PROCESS/UNITS once. Ctrl+B remains local to VTfm. */
static void process_size_units(void)
{
	int item=JPI$_UNITS;
	unsigned int units=0;

	if (LIB$GETJPI(&item,0,0,&units) & 1)
		fsm_unit=(units == 0); /* 0 blocks, 1 bytes in OpenVMS */
}

void start_session()
{
	int	i,
		j,
		comm_w_sc,
		prompt_width,
		show_title,
		title_w,
		a_row,
		a_col;

	char	node_name[30];

#ifdef NAML
	SYS$SET_PROCESS_PROPERTIESW(0,0,0,
			PPROP$C_PARSE_STYLE_TEMP,PARSE_STYLE$C_EXTENDED,0);
#endif

	set_term_pasthru(1);

	get_term_row_col();
	set_term_row_col();

	INST_LAT_FONT;

	history_files(0);

	SMG$CREATE_PASTEBOARD(&pstb_id);

	SMG$CREATE_VIRTUAL_KEYBOARD(&keyb_id);
	SMG$SET_KEYPAD_MODE(&keyb_id,&1);

	SMG$CREATE_VIRTUAL_DISPLAY(&term_row_qua,&term_col_qua,
			&main_w,&NO_BORDER,&SMG$M_NORMAL);

	for (i=0; i <= 1; i++)
	{
		for (j=1; j <= 2; j++)
			SMG$CREATE_VIRTUAL_DISPLAY(&cur_dir_w[i][j].row_qua,
						&cur_dir_w[i][j].col_qua,
						&cur_dir_w[i][j].disp_id,
						&SMG$M_BORDER,&SMG$M_NORMAL);

		SMG$CREATE_VIRTUAL_DISPLAY(&cur_dir_w[i][0].row_qua,
					&cur_dir_w[i][0].col_qua,
					&cur_dir_w[i][0].disp_id,
					&NO_BORDER,
					&(SMG$M_REVERSE|SMG$M_BOLD));
	}

	LIB$GETSYI(&SYI$_NODENAME,0,&d_str_desc);

	strncpy(node_name,d_str_desc.dsc$a_pointer,d_str_desc.dsc$w_length);
	node_name[d_str_desc.dsc$w_length]='\0';

	strcpy(comm_prompt,vtfm_bgt[68]);
	strcat(comm_prompt,node_name);
	strcat(comm_prompt,"::");
	strcat(comm_prompt,cuserid(NULL));
	strcat(comm_prompt,"> ");
	comm_w_cq=term_col_qua-strlen(comm_prompt);
	comm_w_sc=term_col_qua-comm_w_cq+1;

	SMG$CREATE_VIRTUAL_DISPLAY(&1,&comm_w_cq,
				&comm_w,&NO_BORDER,&SMG$M_NORMAL);

	SMG$PASTE_VIRTUAL_DISPLAY(&main_w,&pstb_id,&1,&1);
	show_title=read_config(1) && !splash_disabled;

	if (show_title)
	{
		SMG$CREATE_VIRTUAL_DISPLAY(&8,&36,&title_w,
					&SMG$M_BORDER,&SMG$M_REVERSE);

		for (i=0; i <= 7; i++)
		{
			cre_s_str_desc(vtfm_bgt[i]);
			SMG$PUT_LINE(&title_w,&s_str_desc);
		}

		disp_w_label(title_w,vtfm_bgt[8],SMG$K_BOTTOM,2);

		a_row=(term_row_qua-8)/2;
		a_col=(term_col_qua-36)/2+1;

		SMG$PASTE_VIRTUAL_DISPLAY(&title_w,&pstb_id,&a_row,&a_col);

		cursor_to_br();
		color_popup(title_w,a_row,a_col,8,36);

		SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

		disp_w_label(title_w,vtfm_bgt[9],SMG$K_BOTTOM,2);
		cursor_to_br();
		color_popup(title_w,a_row,a_col,8,36);
	}

	PERF(perf_begin("StartPanels"));
	restore_envir();
	process_size_units();

	SMG$ERASE_PASTEBOARD(&pstb_id);

	if (show_title) SMG$DELETE_VIRTUAL_DISPLAY(&title_w);

	SMG$UNPASTE_VIRTUAL_DISPLAY(&main_w,&pstb_id);

	a_row=term_row_qua-1;

	SMG$SET_CURSOR_ABS(&main_w,&a_row,&1);
	cre_s_str_desc(comm_prompt);
	SMG$PUT_LINE(&main_w,&s_str_desc);

	prompt_width=comm_w_sc-2;	/* Exclude the space after > */
	SMG$CHANGE_RENDITION(&main_w,&a_row,&1,&1,&prompt_width,
				&SMG$M_NORMAL,&SMG$M_REVERSE);

	a_col=((term_col_qua-80)/2)+1;

	SMG$CHANGE_RENDITION(&main_w,&term_row_qua,&a_col,&1,&80,
				&SMG$M_NORMAL,&SMG$M_REVERSE);

	for (i=27; i <= 45; i=i+2)
	{
		SMG$SET_CURSOR_ABS(&main_w,&term_row_qua,&a_col);
		cre_s_str_desc(vtfm_bgt[i]);
		SMG$PUT_LINE(&main_w,&s_str_desc,
				&LINE_ADV,&SMG$M_NORMAL,&SMG$M_REVERSE);
		a_col=a_col+strlen(vtfm_bgt[i]);
		SMG$SET_CURSOR_ABS(&main_w,&term_row_qua,&a_col);
		cre_s_str_desc(vtfm_bgt[i+1]);
		SMG$PUT_LINE(&main_w,&s_str_desc);
		a_col=a_col+strlen(vtfm_bgt[i+1]);
	}

	SMG$PASTE_VIRTUAL_DISPLAY(&main_w,&pstb_id,&1,&1);

	SMG$PASTE_VIRTUAL_DISPLAY(&comm_w,&pstb_id,&a_row,&comm_w_sc);

	set_def_dir(cur_dir_parms[oper_dir].dir_spec);

	if (pan_orient)
		rotate_dir_w(0);
	else
	{
		disp_dir_cont(0);
		disp_dir_cont(1);

		paste_dir_w();
		file_bar_on(oper_dir);
	}

	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
}

void end_session()
{
	char	current_dir[4096];
	int	cok_disp_id;

	cok_handler(&cok_disp_id,vtfm_bgt[59],
			vtfm_bgt[60],(term_row_qua-6)/2,
			str_centr_pos(term_col_qua,vtfm_bgt[60])-1,1);

	SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);

	if (key_pr == SMG$K_TRM_CR)
	{
		if (color_chan) SYS$DASSGN(color_chan);
		clear_terminal();
		save_envir();
		PERF(perf_save());

		printf("\033[2;1HCurrent default: %s\n\n",
			getcwd(current_dir,sizeof(current_dir),1) != NULL ?
			current_dir : cur_dir_parms[oper_dir].dir_spec);

		free_dir_memory(1,0);
		free_dir_memory(1,1);
		free_comm_memory();

		exit(0);
	}
}

void set_def_dir(dir_spec)
char	*dir_spec;		/* \0-terminated string */
{
	char	*brack_p;

	$DESCRIPTOR(sys_disk,"SYS$DISK");

	chg_dir_brack_comma(dir_spec);
	str_toupper(dir_spec);

	brack_p=strchr(dir_spec,'[');
	*brack_p='\0';

	cre_s_str_desc(dir_spec);
	LIB$SET_LOGICAL(&sys_disk,&s_str_desc);

	*brack_p='[';
	cre_s_str_desc(brack_p);

	SYS$SETDDIR(&s_str_desc,0,0);
}

void chg_oper_dir()
{
	if (single_panel()) return;
	file_bar_off(oper_dir);
	oper_dir++; oper_dir%=2;
	set_def_dir(cur_dir_parms[oper_dir].dir_spec);
	file_bar_on(oper_dir);
}

void cursor_to_br()
{
	SMG$SET_CURSOR_ABS(&main_w,&term_row_qua,&term_col_qua);
}

void ring_bell(bell_cnt)
int	bell_cnt;
{
	SMG$RING_BELL(&main_w,&bell_cnt);
}

void paste_dir_w()
{
	int	i,
		j;

	for (i=0; i <= 1; i++)
	{
		if (single_panel() && i!=oper_dir) continue;
		for (j=1; j <= 2; j++)
			SMG$PASTE_VIRTUAL_DISPLAY(&cur_dir_w[i][j].disp_id,
					&pstb_id,
					&cur_dir_w[i][j].s_row,
					&cur_dir_w[i][j].s_col);

		SMG$PASTE_VIRTUAL_DISPLAY(&cur_dir_w[i][0].disp_id,
					&pstb_id,
					&cur_dir_w[i][0].s_row,
					&cur_dir_w[i][0].s_col);
	}
}

void disp_w_label(w_disp_id,text_str,at_top_bot,label_sc)
char	*text_str;		/* \0-terminated string */
int	w_disp_id,
	at_top_bot,
	label_sc;
{
	cre_s_str_desc(text_str);
	SMG$LABEL_BORDER(&w_disp_id,&s_str_desc,&at_top_bot,
				&label_sc,&SMG$M_NORMAL,&SMG$M_REVERSE);
}

void sys_file_scan(file_spec)
char	*file_spec;		/* \0-terminated string */
{
	int	i,
		l;

	char	*char_p;

	for (i=0; i<=6; i++)
	{
		fspec_ival[i].fscn$w_length=0;
		fspec_ival[i].fscn$l_addr=0;
		fspec_item[i].name[0]='\0';
	}

	cre_s_str_desc(file_spec);

	SYS$FILESCAN(&s_str_desc,&fspec_ival,0,0,0);

	for (i=0; i<=6; i++)
		if (fspec_ival[i].fscn$l_addr)
	{
		char_p=(char *)fspec_ival[i].fscn$l_addr;
		l=fspec_ival[i].fscn$w_length;
		strncpy(fspec_item[i].name,char_p,l);
		fspec_item[i].name[l]='\0';
	}
}

void chg_dir_brack_comma(dir_spec)
char	*dir_spec;		/* \0-terminated string */
{
	int	i,
		j;

	struct	fspec_item_name	x_fspec_item[7];

	for (i=0; i<=6; i++)
		x_fspec_item[i]=fspec_item[i];

	sys_file_scan(dir_spec);

	for (i=2; i<=3; i++)
	{
		j=0;

		while (fspec_item[i].name[j] != '\0')
		{
			if (fspec_item[i].name[j] == '<')
					fspec_item[i].name[j]='[';
			else
				if (fspec_item[i].name[j] == '>')
						fspec_item[i].name[j]=']';
			else
				if ((fspec_item[i].name[j] == ',') &&
					(fspec_item[i].name[j-1] != '^'))
						fspec_item[i].name[j]='.';
			j++;
		}
	}

	strcpy(dir_spec,"");

	for (i=0; i<=6; i++)
	{
		strcat(dir_spec,fspec_item[i].name);
		fspec_item[i]=x_fspec_item[i];
	}
}

void str_toupper(any_string)
char	any_string[];		/* \0-terminated string */
{
	int	i=0;

	while (any_string[i] != '\0')
	{
		any_string[i]=toupper(any_string[i]);
		i++;
	}
}

void fspec_toupper(file_spec)
char	file_spec[];		/* \0-terminated string */
{
#ifdef NAML
	short	fspec_len;

	int	in_flags=CVTFNM$M_NO_DELIMITERS,
		out_flags;

	char	rms_fspec[800],
		acp_fspec[800]={'\0'};

	struct	dsc$descriptor_s rms_fspec_desc;
	struct	dsc$descriptor_s acp_fspec_desc;

	strcpy(rms_fspec,file_spec);

	cre_s_str_desc(rms_fspec);
	rms_fspec_desc=s_str_desc;

	cre_s_str_desc(acp_fspec);
	acp_fspec_desc=s_str_desc;
	acp_fspec_desc.dsc$w_length=sizeof(acp_fspec);

	SYS$CVT_FILENAME(CVTFNM$C_RMS_TO_ACPQIO,&rms_fspec_desc,
					in_flags,&acp_fspec_desc,
						&fspec_len,&out_flags);
	acp_fspec_desc.dsc$w_length=fspec_len;
	rms_fspec_desc.dsc$w_length=sizeof(rms_fspec);

	in_flags |= CVTFNM$M_FORCE_UPCASE;

	if (out_flags & CVTFNM$M_WORD_CHARS)
				in_flags |= CVTFNM$M_WORD_CHARS;

	SYS$CVT_FILENAME(CVTFNM$C_ACPQIO_TO_RMS,&acp_fspec_desc,
					in_flags,&rms_fspec_desc,
						&fspec_len,&out_flags);
	rms_fspec[fspec_len]='\0';

	strcpy(file_spec,rms_fspec);
#else
	str_toupper(file_spec);
#endif
}

void cre_s_str_desc(any_string)
char	*any_string;		/* \0-terminated string */
{
	s_str_desc.dsc$w_length=strlen(any_string);
	s_str_desc.dsc$a_pointer=any_string;
}

int dir_last_point_pos(dir_spec)
char	dir_spec[];		/* \0-terminated string */
{
	int	cur_pos;

	cur_pos=strlen(dir_spec)+1;

	do
		cur_pos--;

	while ((dir_spec[cur_pos] != '.') ||
		((dir_spec[cur_pos] == '.') &&
			(dir_spec[cur_pos-1] == '^')));

	return cur_pos;
}

void free_comm_memory()
{
	int	i;

	for (i=0; i<comm_stack_qua; i++) free(history[i]);
}

void free_dir_memory(dir_type,dir_sw)
int	dir_type,	/* 1 - cur_dir_cont, 0 - old_dir_cont */
	dir_sw;
{
	int	i;

	if (dir_type)
		for (i=0; i <= cur_dir_parms[dir_sw].dir_fqua; i++)
						free(cur_dir_cont[dir_sw][i]);
	else
		for (i=0; i <= old_dir_parms[dir_sw].dir_fqua; i++)
						free(old_dir_cont[dir_sw][i]);
}

void read_dir(dir_sw)
int	dir_sw;
{
	int	i,
		rms_ret_st,
		stat_ret_st,
		err_sw=0,
		c_text=0,
		dir_fqua=(-1),
		ord_fqua=(-1);

	char	in_file_spec[4000],
		ou_file_spec[4000],
		sysmsg_text[1000],
		*brack_p;

	struct	dsc$descriptor_s find_s_str_desc;
	PERF_TIMER

	PERF(perf.scans[dir_sw]++);
	PERF_START();
	paired_lists=0;
	details[dir_sw].ready=0;
	alloc_dir_memory(1,dir_sw,0);

	cur_dir_parms[dir_sw].sel_fqua=0;
	cur_dir_cont[dir_sw][0]->file_selp=' ';

	brack_p=strchr(cur_dir_parms[dir_sw].dir_spec,'[');

	if (chk_substr_wocircum(brack_p,".") == 0)

						/* Root Directory */
	{
		cur_dir_cont[dir_sw][0]->file_type=(-3);
		cur_dir_cont[dir_sw][0]->file_spec[0]='\0';
	}
	else					/* Not Root Directory */
	{
		cur_dir_cont[dir_sw][0]->file_type=(-2);
		strcpy(cur_dir_cont[dir_sw][0]->file_spec,"..");

						/* Create UP--DIR file spec */

		strcpy(ou_file_spec,cur_dir_parms[dir_sw].dir_spec);
		i=dir_last_point_pos(ou_file_spec); ou_file_spec[i]=']';
		i=strlen(ou_file_spec); ou_file_spec[i-1]='\0';
		strcat(strcat(ou_file_spec,vtfm_bgt[26]),";1");

						/* Get UP--DIR date */

		stat_ret_st=stat(ou_file_spec,&file_info);

		if (stat_ret_st == 0)
		{
			cur_dir_cont[dir_sw][0]->file_type=(-1);

			file_ctime=localtime(&file_info.st_ctime);

			cur_dir_cont[dir_sw][0]->file_cdt[0]=
						file_ctime->tm_year+1900;
			cur_dir_cont[dir_sw][0]->file_cdt[1]=
						file_ctime->tm_mon+1;
			cur_dir_cont[dir_sw][0]->file_cdt[2]=
						file_ctime->tm_mday;
			cur_dir_cont[dir_sw][0]->file_cdt[3]=
						file_ctime->tm_hour;
			cur_dir_cont[dir_sw][0]->file_cdt[4]=
						file_ctime->tm_min;
			cur_dir_cont[dir_sw][0]->file_cdt[5]=
						file_ctime->tm_sec;
		}
		else
			for (i=0; i <=5; i++)
				cur_dir_cont[dir_sw][0]->file_cdt[i]=0;

		dir_fqua=0;
	}

	strcat(strcpy(in_file_spec,
			cur_dir_parms[dir_sw].dir_spec),
				cur_dir_parms[dir_sw].find_spec);
	cre_s_str_desc(in_file_spec);
	find_s_str_desc=s_str_desc;

	do
	{
		rms_ret_st=LIB$FIND_FILE(&find_s_str_desc,&d_str_desc,
					&c_text,0,0,0,&LIB$M_FIL_LONG_NAMES);

		if (rms_ret_st == RMS$_NORMAL)
		{
			PERF(perf.entries[dir_sw]++);
			strncpy(ou_file_spec,
				d_str_desc.dsc$a_pointer,
				d_str_desc.dsc$w_length);
			ou_file_spec[d_str_desc.dsc$w_length]='\0';

			sys_file_scan(ou_file_spec);

			strcat(strcat(strcpy(ou_file_spec,
						fspec_item[4].name),
						fspec_item[5].name),
						fspec_item[6].name);

			if (strcmp(fspec_item[5].name,vtfm_bgt[26]) == 0)
			{
				dir_fqua++;

				if (dir_fqua)
					alloc_dir_memory(1,dir_sw,dir_fqua);

				cur_dir_cont[dir_sw][dir_fqua]->file_type=0;
				cur_dir_cont[dir_sw][dir_fqua]->file_selp=' ';

			strcpy(cur_dir_cont[dir_sw][dir_fqua]->file_spec,
								ou_file_spec);
			}
			else
			{
				ord_fqua++;

				alloc_dir_memory(0,dir_sw,ord_fqua);

				ord_dir_file[ord_fqua]->file_type=0;
				ord_dir_file[ord_fqua]->file_selp=' ';

				strcpy(ord_dir_file[ord_fqua]->file_spec,
								ou_file_spec);
			}
		}
		else
			if (rms_ret_st != RMS$_NMF)
		{
			err_sw=1;

			switch (rms_ret_st)
		{
			case	RMS$_DEV:
					strcpy(sysmsg_text,vtfm_bgt[10]);
						break;
			case	RMS$_DIR:
			case	RMS$_SYN:
					strcpy(sysmsg_text,vtfm_bgt[53]);
						break;
			case	RMS$_DNF:
					strcpy(sysmsg_text,vtfm_bgt[12]);
						break;
			case	RMS$_DNR:
					strcpy(sysmsg_text,vtfm_bgt[13]);
						break;
			case	RMS$_FND:
					strcpy(sysmsg_text,vtfm_bgt[14]);
						break;
			case	RMS$_FNF:
					strcpy(sysmsg_text,vtfm_bgt[15]);
						break;
			case	RMS$_LNE:
					strcpy(sysmsg_text,vtfm_bgt[48]);
						break;
			case	RMS$_PRV:
					strcpy(sysmsg_text,vtfm_bgt[16]);
						break;
			default:
				sprintf(sysmsg_text,vtfm_bgt[17],rms_ret_st);
		}
		}
	}
	while ((err_sw == 0) &&
			(rms_ret_st != RMS$_NMF) &&
			((dir_fqua+ord_fqua+1) < (MAX_DIR_FQUA-1)));

	LIB$FIND_FILE_END(&c_text);

	if ((dir_fqua+ord_fqua+1) < 0)
	{
		if (err_sw)
			strcat(cur_dir_cont[dir_sw][0]->file_spec,
							sysmsg_text);
		else
			strcat(cur_dir_cont[dir_sw][0]->file_spec,
							vtfm_bgt[15]);
		cur_dir_parms[dir_sw].dir_fqua=
		cur_dir_parms[dir_sw].ord_fqua=0;
	}
	else
	{
		if (ord_fqua >= 0)
			for (i=0; i <= ord_fqua; i++)
			{
				dir_fqua++;
				cur_dir_cont[dir_sw][dir_fqua]=ord_dir_file[i];
			}

		cur_dir_parms[dir_sw].dir_fqua=dir_fqua;
		cur_dir_parms[dir_sw].ord_fqua=ord_fqua+1;

		if (err_sw)
		{
			if (dir_fqua)
			{
				alloc_dir_memory(0,dir_sw,0);

				memcpy(ord_dir_file[0],
					cur_dir_cont[dir_sw][0],
						sizeof(struct tag_dir_cont));

				free_dir_memory(1,dir_sw);
				cur_dir_cont[dir_sw][0]=ord_dir_file[0];
			}

			if (cur_dir_cont[dir_sw][0]->file_type >= 0)
			{
				cur_dir_cont[dir_sw][0]->file_type=(-3);
				cur_dir_cont[dir_sw][0]->file_spec[0]='\0';
			}

			strcat(cur_dir_cont[dir_sw][0]->file_spec,sysmsg_text);

			cur_dir_parms[dir_sw].dir_fqua=
			cur_dir_parms[dir_sw].ord_fqua=0;
		}
		else
			if ((dir_fqua == 0) &&
				(cur_dir_cont[dir_sw][0]->file_type < 0))
				strcat(cur_dir_cont[dir_sw][0]->file_spec,
								vtfm_bgt[15]);
	}
	PERF_STOP(scan[dir_sw]);
}

/* Selection and the reverse-video cursor are independent attributes. */
static int file_rendition(int dir_sw,int dir_cpos)
{
	return cur_dir_cont[dir_sw][dir_cpos]->file_selp == '*' ?
		SMG$M_BOLD : SMG$M_NORMAL;
}

void disp_ext_fspec(dir_sw,dir_cpos)
int	dir_sw,
	dir_cpos;
{
	int	rendition=file_rendition(dir_sw,dir_cpos);
	int	width=cur_dir_w[dir_sw][1].col_qua;

	ext_file_spec[0]=cur_dir_cont[dir_sw][dir_cpos]->file_selp;

	sys_file_scan(cur_dir_cont[dir_sw][dir_cpos]->file_spec);

	if (strcmp(fspec_item[5].name,
			vtfm_bgt[26]) == 0)
	{
		ext_file_spec[1]='/';
		ext_file_spec[2]='\0';
	}
	else
		ext_file_spec[1]='\0';

	strcat(ext_file_spec,cur_dir_cont[dir_sw][dir_cpos]->file_spec);

	/* Keep the last visible character. Only the border gets a marker. */
	clipped[dir_sw][dir_cpos]=(strlen(ext_file_spec)>width);
	edge_dirty[dir_sw]=1;
	if (clipped[dir_sw][dir_cpos]) ext_file_spec[width]='\0';

	cre_s_str_desc(ext_file_spec);
	SMG$PUT_LINE(&cur_dir_w[dir_sw][1].disp_id,&s_str_desc,
				&LINE_ADV,&rendition);
}

static void panel_header(int dir_sw)
{
	char	full_spec[4000];
	strcat(strcpy(full_spec,
		cur_dir_parms[dir_sw].dir_spec),
			cur_dir_parms[dir_sw].find_spec);

	/* Keep the last visible character. The marker occupies the border. */
	header_clipped[dir_sw]=(strlen(full_spec)>cur_dir_w[dir_sw][0].col_qua);
	edge_dirty[dir_sw]=1;
	if (header_clipped[dir_sw]) full_spec[cur_dir_w[dir_sw][0].col_qua]='\0';
	cre_s_str_desc(full_spec);
	SMG$PUT_LINE(&cur_dir_w[dir_sw][0].disp_id,&s_str_desc);
}

void disp_dir_cont(dir_sw)
int	dir_sw;
{
	int	i,
		xpos,
		disp_fqua,
		a_row=1,
		a_col=1;

	PERF_TIMER
	if (single_panel() && dir_sw!=oper_dir) return;
	panel_header(dir_sw);
	if (pan_orient) { draw_details(dir_sw); return; }

	PERF(perf.draws[dir_sw]++);
	PERF_START();

	SMG$SET_CURSOR_ABS(&cur_dir_w[dir_sw][1].disp_id,&a_row,&a_col);

	cur_dir_parms[dir_sw].dir_wpos=0;

	do
	{
		cur_dir_parms[dir_sw].dir_wpos++;
		xpos=cur_dir_parms[dir_sw].dir_cpos-
				cur_dir_parms[dir_sw].dir_wpos+1;
	}
	while ((xpos > 0) &&
		(cur_dir_parms[dir_sw].dir_wpos <
			 cur_dir_w[dir_sw][1].row_qua));

	if (cur_dir_parms[dir_sw].dir_fqua <
			cur_dir_w[dir_sw][1].row_qua-1)
		disp_fqua=cur_dir_parms[dir_sw].dir_fqua+1;
	else
		disp_fqua=cur_dir_w[dir_sw][1].row_qua;

	for (i=1; i <= disp_fqua; i++)
			disp_ext_fspec(dir_sw,xpos+i-1);

	PERF_STOP(draw[dir_sw]);
	disp_file_stat(dir_sw);
}

void file_bar_on(dir_sw)
int	dir_sw;
{
	int	rendition=file_rendition(dir_sw,cur_dir_parms[dir_sw].dir_cpos);
	int	a_row=1,
		a_col=1;

	if (pan_orient) { detail_bar(dir_sw,1); return; }

	SMG$SET_CURSOR_ABS(&cur_dir_w[dir_sw][1].disp_id,
				&cur_dir_parms[dir_sw].dir_wpos,&a_col);

	SMG$CHANGE_RENDITION(&cur_dir_w[dir_sw][1].disp_id,
				&cur_dir_parms[dir_sw].dir_wpos,&a_col,
				&a_row,&cur_dir_w[dir_sw][1].col_qua,
				&rendition,&SMG$M_REVERSE);
}

void file_bar_off(dir_sw)
int	dir_sw;
{
	int	rendition=file_rendition(dir_sw,cur_dir_parms[dir_sw].dir_cpos);
	int	a_row=1,
		a_col=1;

	if (pan_orient) { detail_bar(dir_sw,0); return; }

	SMG$CHANGE_RENDITION(&cur_dir_w[dir_sw][1].disp_id,
				&cur_dir_parms[dir_sw].dir_wpos,&a_col,
				&a_row,&cur_dir_w[dir_sw][1].col_qua,
				&rendition);
}

void prev_dir_file(dir_sw)
int	dir_sw;
{
	int	i,
		a_row=1,
		a_col=1;

	if (pan_orient) { move_detail(dir_sw,-1,0,0); return; }

	if (cur_dir_parms[dir_sw].dir_wpos > 1)
	{
		file_bar_off(dir_sw);
		cur_dir_parms[dir_sw].dir_cpos--;
		cur_dir_parms[dir_sw].dir_wpos--;
		disp_file_stat(dir_sw);
		file_bar_on(dir_sw);
	}
	else
	{
		if (cur_dir_parms[dir_sw].dir_cpos)
		{
			file_bar_off(dir_sw);
			cur_dir_parms[dir_sw].dir_cpos--;
			i=cur_dir_parms[dir_sw].dir_cpos;

			SMG$SCROLL_DISPLAY_AREA(&cur_dir_w[dir_sw][1].disp_id,
						&a_row,&a_col,
						&cur_dir_w[dir_sw][1].row_qua,
						&cur_dir_w[dir_sw][1].col_qua,
							&SMG$M_DOWN);
			disp_ext_fspec(dir_sw,i);
			disp_file_stat(dir_sw);
			file_bar_on(dir_sw);
		}
		else
			ring_bell(1);
	}
}

void next_dir_file(dir_sw)
int	dir_sw;
{
	int	i,
		a_row,
		a_col=1;

	if (pan_orient) { move_detail(dir_sw,1,0,0); return; }

	a_row=cur_dir_w[dir_sw][1].row_qua;

	if (cur_dir_parms[dir_sw].dir_cpos <
			cur_dir_parms[dir_sw].dir_fqua)
	{
		if (cur_dir_parms[dir_sw].dir_wpos < a_row)
		{
			file_bar_off(dir_sw);
			cur_dir_parms[dir_sw].dir_cpos++;
			cur_dir_parms[dir_sw].dir_wpos++;
			disp_file_stat(dir_sw);
			file_bar_on(dir_sw);
		}
		else
		{
			file_bar_off(dir_sw);
			cur_dir_parms[dir_sw].dir_cpos++;
			i=cur_dir_parms[dir_sw].dir_cpos;

			SMG$SCROLL_DISPLAY_AREA(&cur_dir_w[dir_sw][1].disp_id);

			SMG$SET_CURSOR_ABS(&cur_dir_w[dir_sw][1].disp_id,
							&a_row,&a_col);
			disp_ext_fspec(dir_sw,i);
			disp_file_stat(dir_sw);
			file_bar_on(dir_sw);
		}
	}
	else
		ring_bell(1);
}

/* Scale used 512-byte blocks, truncating to two decimal places. */
static void format_used_size(char *out,unsigned int blocks,int block_mode)
{
	static const char *suffix[]={"KB","MB","GB","TB"};
	unsigned int unit=0,whole,fraction;
	unsigned long long divisor=2;

	if (block_mode)
	{
		sprintf(out,"%u block%s",blocks,blocks == 1 ? "" : "s");
		return;
	}

	while (unit < 3 && blocks >= divisor*1024)
	{
		divisor*=1024;
		unit++;
	}

	whole=(unsigned int)(blocks/divisor);
	fraction=(unsigned int)((blocks%divisor)*100/divisor);
	if (fraction)
		sprintf(out,"%u.%02u%s",whole,fraction,suffix[unit]);
	else
		sprintf(out,"%u%s",whole,suffix[unit]);
}

static void read_file_details(int dir_sw,int i,struct detail_entry *out)
{
	struct tag_dir_cont *file=cur_dir_cont[dir_sw][i];
	char fspec[4000];
	int f_uchar=0,rms_ret_st;
	short time_parts[7]={0};
	struct XABPRO in_xabpro;
	char acl_buf[256];
	struct
	{
		short	buf_len,
			item_code;
		int	buf_addr,
			rlen_addr,
			item_list_end;
	}
		item_list;

	struct	FAB	in_fab;

#ifdef NAML
	struct	NAML	in_nam;
#endif

	struct	XABDAT	in_xabdat;

	struct	XABFHC	in_xabfhc;

	struct	XABITM	in_xabitm;

	cur_dir_cont[dir_sw][i]->file_type=0;
	strcpy(fspec,cur_dir_parms[dir_sw].dir_spec);
	strcat(fspec,cur_dir_cont[dir_sw][i]->file_spec);
	in_fab=cc$rms_fab;
	in_xabdat=cc$rms_xabdat;
	in_xabfhc=cc$rms_xabfhc;
	memset(&in_xabitm,0,sizeof in_xabitm);
	in_xabitm.xab$b_bln=XAB$C_ITMLEN;
	in_xabitm.xab$b_cod=XAB$C_ITM;
	in_xabitm.xab$l_nxt=NULL;
#ifdef NAML
	in_nam=cc$rms_naml;
	in_fab.fab$l_fna=(char *)(-1);
	in_fab.fab$b_fns=0;
	in_fab.fab$l_naml=&in_nam;
	in_nam.naml$l_long_filename=fspec;
	in_nam.naml$l_long_filename_size=strlen(fspec);
#else
	in_fab.fab$l_fna=fspec;
	in_fab.fab$b_fns=strlen(fspec);
#endif
	in_fab.fab$w_ifi=0;
	in_fab.fab$l_xab=&in_xabdat;
	in_xabdat.xab$l_nxt=&in_xabfhc;
	/* Both panel layouts read attributes while other processes may write. */
	in_fab.fab$b_fac=FAB$M_GET;
	in_fab.fab$b_shr=FAB$M_SHRGET | FAB$M_SHRPUT |
			 FAB$M_SHRUPD | FAB$M_SHRDEL;
	if (pan_orient)
	{
		in_xabpro=cc$rms_xabpro;
		/* RMS returns the full ACL length even for a partial read. */
		in_xabpro.xab$l_aclbuf=acl_buf;
		in_xabpro.xab$w_aclsiz=sizeof acl_buf;
		in_xabfhc.xab$l_nxt=&in_xabpro;
		in_xabpro.xab$l_nxt=&in_xabitm;
	}
	else in_xabfhc.xab$l_nxt=&in_xabitm;
	in_xabitm.xab$l_itemlist=&item_list;
	in_xabitm.xab$b_mode=XAB$K_SENSEMODE;
	item_list.buf_len=4;
	item_list.item_code=XAB$_UCHAR_DIRECTORY;
	item_list.buf_addr=(int)(&f_uchar);
	item_list.rlen_addr=0;
	item_list.item_list_end=0;
	PERF(perf.opens[dir_sw]++);
	rms_ret_st=SYS$OPEN(&in_fab);
	if (rms_ret_st & 1)
	{
		/* NUMTIM writes seven words. Keep only the first six (through seconds). */
		SYS$NUMTIM(time_parts,&in_xabdat.xab$q_cdt);
		memcpy(file->file_cdt,time_parts,sizeof file->file_cdt);
		if (pan_orient)
		{
			out->protection=in_xabpro.xab$w_pro;
			out->uic=in_xabpro.xab$l_uic;
			out->has_acl=(in_xabpro.xab$l_aclsts & 1) &&
				     in_xabpro.xab$w_acllen!=0;
		}
		file->file_type=f_uchar ? 2 : 1;
		/* EBK is the EOF block. Count it only if partly used. */
		out->blocks=(unsigned int)in_xabfhc.xab$l_ebk;
		if (out->blocks && !in_xabfhc.xab$w_ffb) out->blocks--;
		SYS$CLOSE(&in_fab);
	}
	else
	{
		PERF(perf.failed[dir_sw]++);
		out->open_status=rms_ret_st;
		out->open_stv=in_fab.fab$l_stv;
	}
}

/* DIRECTORY-style units: truncate whole KB, retaining half a KB for
 * a one-block file. Sum blocks first, then format the total once. */
static void detail_size(char *out,unsigned long long blocks,int total)
{
	static const char *suffix[]={"KB","MB","GB","TB","PB"};
	int unit=0;
	if (fsm_unit)
	{
		sprintf(out,"%llu",blocks);
		if (total) strcat(out,blocks==1 ? " block." : " blocks.");
		return;
	}
	if (blocks==1) { strcpy(out,"0.50KB"); return; }
	blocks/=2;
	while (blocks>=1024 && unit<4) { blocks/=1024; unit++; }
	sprintf(out,"%llu%s",blocks,suffix[unit]);
}

static void detail_protection(char *out,unsigned int mask)
{
	int group,bit;
	*out++='(';
	for (group=0;group<4;group++,mask>>=4)
	{
		if (group) *out++=',';
		for (bit=0;bit<4;bit++)
			if (!(mask & (1u<<bit))) *out++="RWED"[bit];
	}
	*out++=')';
	*out='\0';
}

/* Reuse translations within this directory scan, including numeric fallbacks. */
static void detail_owner(struct detail_entry *item,struct detail_entry **cache)
{
	unsigned int uic=item->uic,slot=(uic^(uic>>16))&63;
	unsigned short len=0;
	struct dsc$descriptor_s desc={0,DSC$K_DTYPE_T,DSC$K_CLASS_S};

	if (cache[slot] && cache[slot]->uic==uic)
	{
		PERF(perf.hits++);
		strcpy(item->owner,cache[slot]->owner);
		return;
	}
	PERF(perf.misses++);
	desc.dsc$w_length=sizeof item->owner-1;
	desc.dsc$a_pointer=item->owner;
	if (uic && uic!=0xffffffffu &&
	    (SYS$IDTOASC(uic,&len,&desc,0,0,0)&1) && len && len<sizeof item->owner)
		item->owner[len]='\0';
	else
		sprintf(item->owner,"[%o,%o]",uic>>16,uic&0xffffu);
	cache[slot]=item;
}

/* Size and timestamp take 32 columns. Reserve 22 for protection and ACL. */
#define DETAIL_PREFIX 32
#define DETAIL_WIDTH 58
/* Positions belong to the view. RMS order and file indices stay unchanged. */
static int name_compare(const char *a,const char *b)
{
	int ca,cb;
	for (;;a++,b++)
	{
		ca=toupper((unsigned char)*a);
		cb=toupper((unsigned char)*b);
		if (ca!=cb) return ca-cb;
		if (!ca) return 0;
		if (ca==';' && isdigit((unsigned char)a[1]) &&
		    isdigit((unsigned char)b[1]))
		{
			char *ea,*eb;
			long va=strtol(a+1,&ea,10),vb=strtol(b+1,&eb,10);
			if (!*ea && !*eb) return (va>vb)-(va<vb);
		}
	}
}

static int detail_compare(int panel,int a,int b)
{
	struct detail_panel *d=&details[panel];
	struct tag_dir_cont *x=cur_dir_cont[panel][a],*y=cur_dir_cont[panel][b];
	int i,cmp=0;
	unsigned int ax,by;

	/* read_dir puts ordinary files after the directory entries. */
	i=cur_dir_parms[panel].dir_fqua+1-cur_dir_parms[panel].ord_fqua;
	if ((a<i)!=(b<i)) return (a>=i)-(b>=i);
	if (d->key=='N') cmp=name_compare(x->file_spec,y->file_spec);
	else
	{
		/* Keep unreadable dates and sizes last in either direction. */
		if (!x->file_type || !y->file_type)
			return (!x->file_type)-(!y->file_type);
		if (d->key=='S')
		{
			ax=d->item[a].blocks;
			by=d->item[b].blocks;
			cmp=(ax>by)-(ax<by);
		}
		else
			for (i=0;i<6 && !cmp;i++)
				cmp=x->file_cdt[i]-y->file_cdt[i];
	}
	return d->direction*cmp;
}

static void sort_progress(int id,int done,int passes)
{
	char bar[41];
	int n=40*done/passes;
	memset(bar,'$',n);
	bar[n]='\0';
	cre_s_str_desc(bar);
	SMG$PUT_CHARS(&id,&s_str_desc,&2,&2);
	if (colors_enabled && has_color(C_POPUP))
		color_popup(id,(term_row_qua-3)/2,(term_col_qua-42)/2,3,42);
	else SMG$FLUSH_BUFFER(&pstb_id);
}

/* Stable bottom-up merge. Only integer indices move, never file records. */
static void order_details(int panel,int progress)
{
	static int scratch[MAX_DIR_FQUA];
	struct detail_panel *d=&details[panel];
	int n=cur_dir_parms[panel].dir_fqua+1;
	int first=cur_dir_cont[panel][0]->file_type<0;
	int width,left,mid,right,a,b,k,passes=0,done=0,id=0;
	int *src=d->order,*dst=scratch,*tmp;

	for (k=0;k<n;k++) src[k]=k;
	if (!d->key || n-first<2) return;
	for (width=1;width<n-first;width*=2) passes++;
	if (progress)
		disp_mess(&id," SORTING ","                                        ",
			(term_row_qua-3)/2,(term_col_qua-42)/2);
	for (width=1;width<n-first;width*=2)
	{
		for (left=first;left<n;left+=2*width)
		{
			mid=left+width;
			if (mid>n) mid=n;
			right=mid+width;
			if (right>n) right=n;
			a=left; b=mid;
			for (k=left;k<right;k++)
				if (b==right || (a<mid && detail_compare(panel,src[a],src[b])<=0))
					dst[k]=src[a++];
				else dst[k]=src[b++];
		}
		tmp=src; src=dst; dst=tmp;
		done++;
		if (progress && (done==passes || done%2==0))
			sort_progress(id,done,passes);
	}
	if (src!=d->order)
		memcpy(d->order+first,src+first,(n-first)*sizeof(int));
	if (progress) SMG$DELETE_VIRTUAL_DISPLAY(&id);
}

static void layout_details(int panel,int progress)
{
	struct detail_panel *d=&details[panel];
	struct tag_dir_cont *file;
	int i,len,row=0,width=cur_dir_w[panel][1].col_qua;

	PERF_TIMER
	PERF_START();
	order_details(panel,progress);
	for (i=0;i<=cur_dir_parms[panel].dir_fqua;i++)
	{
		file=cur_dir_cont[panel][d->order[i]];
		d->item[d->order[i]].position=i;
		d->start[i]=row;
		len=1+(file->file_type==2)+(int)strlen(file->file_spec);
		row+=(len+width-1)/width;
		if (file->file_type>=0)
		{
			int span=DETAIL_WIDTH+d->owner_width;
			if (span>width && file->file_type) { row++; span=DETAIL_PREFIX; }
			if (len+2+span>width) row++;
		}
	}
	d->start[i]=row;
	d->top=0;
	PERF_STOP(layout);
}

static void clear_order(int panel)
{
	struct detail_panel *d=&details[panel];
	if (!d->key) return;
	d->key=d->direction=0;
	if (d->ready) layout_details(panel,0);
}

static void detail_status(int panel,char *text)
{
	int id=cur_dir_w[panel][2].disp_id;
	SMG$ERASE_DISPLAY(&id);
	cre_s_str_desc(text);
	if (s_str_desc.dsc$w_length>cur_dir_w[panel][2].col_qua)
		s_str_desc.dsc$w_length=cur_dir_w[panel][2].col_qua;
	SMG$PUT_CHARS(&id,&s_str_desc,&1,&1);
}

static void detail_progress(int panel,int done,int total)
{
	char text[96],bar[25];
	int n=24*done/total;
	memset(bar,' ',24);
	memset(bar,'$',n);
	bar[24]=0;
	sprintf(text,"Reading file details [%s] %d/%d",bar,done,total);
	detail_status(panel,text);
	SMG$FLUSH_BUFFER(&pstb_id);
}

static void copy_details(int panel)
{
	struct detail_panel *d=&details[panel],*src=&details[1-panel];
	int i,last=cur_dir_parms[panel].dir_fqua;
	PERF_TIMER
	PERF_START();
	memcpy(d->item,src->item,(last+1)*sizeof d->item[0]);
	d->count=src->count;
	d->unknown=src->unknown;
	d->owner_width=src->owner_width;
	d->total=src->total;
	for (i=0;i<=last;i++)
	{
		struct tag_dir_cont *to=cur_dir_cont[panel][i],*from=cur_dir_cont[1-panel][i];
		to->file_type=from->file_type;
		memcpy(to->file_cdt,from->file_cdt,sizeof to->file_cdt);
	}
	PERF_STOP(copy[panel]);
}

static void load_details(int panel)
{
	struct detail_panel *d=&details[panel];
	struct tag_dir_cont *file;
	struct detail_entry *cache[64]={0};
	int i,len,total=cur_dir_parms[panel].dir_fqua+1-
		(cur_dir_cont[panel][0]->file_type<0);
	long long next=clock_ticks()+5000000;
	PERF_TIMER
	PERF_START();
	d->count=d->unknown=d->owner_width=0;
	d->total=0;
	for (i=0;i<=cur_dir_parms[panel].dir_fqua;i++)
	{
		file=cur_dir_cont[panel][i];
		if (file->file_type>=0)
		{
			read_file_details(panel,i,&d->item[i]);
			d->count++;
			if (file->file_type)
			{
				d->total+=d->item[i].blocks;
				detail_owner(&d->item[i],cache);
				len=strlen(d->item[i].owner);
				if (len>d->owner_width) d->owner_width=len;
			}
			else d->unknown++;
			if (!(d->count%64) && d->count<total)
			{
				long long now=clock_ticks();
				if (now>=next)
				{
					detail_progress(panel,d->count,total);
					next=now+1500000;
				}
			}
		}
	}
	PERF_STOP(meta[panel]);
}

static void prepare_details(int panel)
{
	struct detail_panel *d=&details[panel];
	if (d->ready) return;
	if (paired_lists && details[1-panel].ready)
		copy_details(panel);
	else
		load_details(panel);
	if (d->key && strcmp(d->sort_dir,cur_dir_parms[panel].dir_spec))
		d->key=d->direction=0;
	layout_details(panel,0);
	d->ready=1;
}

static void detail_text(char *text,struct tag_dir_cont *file,
			struct detail_entry *item,int owner_width)
{
	static const char *months[]={"???","JAN","FEB","MAR","APR","MAY","JUN",
				    "JUL","AUG","SEP","OCT","NOV","DEC"};
	short *t=file->file_cdt;
	char size[40],prot[24];
	if (!file->file_type)
	{
		sprintf(text,"         ?  SYS$OPEN failed (RMS %08X, STV %08X)",
			item->open_status,item->open_stv);
		return;
	}
	detail_size(size,item->blocks,0);
	detail_protection(prot,item->protection);
	if (item->has_acl) strcat(prot,"+");
	sprintf(text,"%10s  %02d-%s-%04d %02d:%02d:%02d  %-*s  %s",
		size,t[2],months[t[1]>=1 && t[1]<=12 ? t[1] : 0],t[0],
		t[3],t[4],t[5],owner_width,item->owner,prot);
}

static void detail_summary(int panel)
{
	struct detail_panel *d=&details[panel];
	int n=cur_dir_parms[panel].sel_fqua;
	char text[160],size[40];
	detail_size(size,d->total,1);
	sprintf(text,"Total of %d file%s, %s",d->count,d->count==1?"":"s",size);
	if (d->unknown) sprintf(text+strlen(text)," (%d unknown)",d->unknown);
	if (n) sprintf(text+strlen(text)," | %d selected",n);
	if (d->key) sprintf(text+strlen(text)," | %s %s",
		d->key=='N'?"Name":d->key=='D'?"Date":"Size",d->direction>0?"Asc":"Desc");
	detail_status(panel,text);
}

static void draw_details(int panel)
{
	struct detail_panel *d=&details[panel];
	struct tag_dir_parms *p=&cur_dir_parms[panel];
	struct tag_dir_cont *file;
	int id=cur_dir_w[panel][1].disp_id,width=cur_dir_w[panel][1].col_qua;
	int height=cur_dir_w[panel][1].row_qua,col,span;
	int i,line,offset,len,rendition;
	char name[804],text[100];

	PERF_TIMER
	if (single_panel() && panel!=oper_dir) return;
	prepare_details(panel);
	PERF(perf.draws[panel]++);
	PERF_START();
	span=DETAIL_WIDTH+d->owner_width;
	i=d->item[p->dir_cpos].position;
	if (d->start[i+1]-d->start[i]>height)
	{
		if (d->top<d->start[i]) d->top=d->start[i];
		if (d->top>d->start[i+1]-height) d->top=d->start[i+1]-height;
	}
	else if (d->start[i+1]>d->top+height)
		d->top=d->start[i+1]-height;
	else if (d->top>d->start[i]) d->top=d->start[i];
	p->dir_wpos=d->start[i]-d->top+1;
	if (p->dir_wpos<1) p->dir_wpos=1;
	SMG$ERASE_DISPLAY(&id);
	for (i=detail_index(panel,d->top);i>=0 && i<=p->dir_fqua;i++)
	{
		line=d->start[i]-d->top+1;
		if (line>height) break;
		file=cur_dir_cont[panel][d->order[i]];
		rendition=file_rendition(panel,d->order[i]);
		sprintf(name,"%c%s%s",file->file_selp,file->file_type==2?"/":"",
			file->file_spec);
		len=strlen(name);
		for (offset=0;offset<len && line<=height;offset+=width,line++)
		{
			if (line<1) continue;
			cre_s_str_desc(name+offset);
			if (s_str_desc.dsc$w_length>width) s_str_desc.dsc$w_length=width;
			SMG$PUT_CHARS(&id,&s_str_desc,&line,&1,&ERASE_FLAG,&rendition);
		}
		line=d->start[i+1]-d->top;
		if (file->file_type>=0 && line>=1 && line<=height+1)
		{
			detail_text(text,file,&d->item[d->order[i]],d->owner_width);
			col=width-span+1;
			if (col<1 && file->file_type)
			{
				/* On narrow screens wrap before the owner, never inside it. */
				if (line>1)
				{
					line--;
					col=width-DETAIL_PREFIX+1;
					cre_s_str_desc(text);
					s_str_desc.dsc$w_length=DETAIL_PREFIX;
					SMG$PUT_CHARS(&id,&s_str_desc,&line,&col,&ERASE_FLAG,&rendition);
					line++;
				}
				col=width-(span-DETAIL_PREFIX-2)+1;
				cre_s_str_desc(text+DETAIL_PREFIX+2);
			}
			else
			{
				if (col<1) col=1;
				cre_s_str_desc(text);
			}
			if (line>height) continue;
			SMG$PUT_CHARS(&id,&s_str_desc,&line,&col,&ERASE_FLAG,&rendition);
		}
	}
	detail_summary(panel);
	PERF_STOP(draw[panel]);
}

static void detail_bar(int panel,int on)
{
	int i=cur_dir_parms[panel].dir_cpos,first=cur_dir_parms[panel].dir_wpos;
	int n,rendition;
	int reverse=on ? SMG$M_REVERSE : 0;
	if (!details[panel].ready) return;
	n=details[panel].start[details[panel].item[i].position+1]-details[panel].top-first+1;
	rendition=file_rendition(panel,i);
	if (n>cur_dir_w[panel][1].row_qua-first+1)
		n=cur_dir_w[panel][1].row_qua-first+1;
	if (n>0)
		SMG$CHANGE_RENDITION(&cur_dir_w[panel][1].disp_id,&first,&1,&n,
			&cur_dir_w[panel][1].col_qua,&rendition,&reverse);
}

static void detail_units(void)
{
	draw_details(0);
	draw_details(1);
	file_bar_on(oper_dir);
}

static void move_detail(int panel,int direction,int page,int jump)
{
	struct detail_panel *d=&details[panel];
	struct tag_dir_parms *p=&cur_dir_parms[panel];
	int height=cur_dir_w[panel][1].row_qua;
	int i=d->item[p->dir_cpos].position,last=p->dir_fqua,target;

	if (page && !jump && d->start[i+1]-d->start[i]>height &&
	    (direction>0 ? d->top+height<d->start[i+1] : d->top>d->start[i]))
	{
		d->top+=direction*height;
		draw_details(panel);
		file_bar_on(panel);
		return;
	}
	if (jump) target=direction<0 ? 0 : last;
	else if (!page) target=i+direction;
	else if (direction>0)
	{
		target=detail_index(panel,d->top+height);
		if (target<0) target=last;
		else if (target<=i) target=i+1;
	}
	else
	{
		target=detail_index(panel,d->top-1);
		if (target<0) target=0;
	}
	if (target<0 || target>last || (target==i && !jump)) { ring_bell(1); return; }
	if (!page && d->start[target]>=d->top &&
	    d->start[target+1]<=d->top+height)
	{
		file_bar_off(panel);
		p->dir_cpos=d->order[target];
		p->dir_wpos=d->start[target]-d->top+1;
		file_bar_on(panel);
		return;
	}
	p->dir_cpos=d->order[target];
	if (page)
	{
		if (direction>0 && !jump) d->top=d->start[target];
		else if (target==0 && direction<0) d->top=0;
		else
		{
			d->top=d->start[target+1]-height;
			if (d->top<0) d->top=0;
		}
	}
	draw_details(panel);
	file_bar_on(panel);
}

void disp_file_stat(dir_sw)
int	dir_sw;
{
	char	fsize_str[1000],
		fstat_str[1000];

	int i,j,k,l;
	struct detail_entry meta={0};

	k=cur_dir_w[dir_sw][2].col_qua;
	sprintf(fstat_str,"%*s",k," ");

	i=cur_dir_parms[dir_sw].dir_cpos;

	if (cur_dir_cont[dir_sw][i]->file_type != (-3))
	{
		if (cur_dir_cont[dir_sw][i]->file_type >= 0)
		{
			PERF_TIMER
			PERF_START();
			read_file_details(dir_sw,i,&meta);
			PERF_STOP(meta[dir_sw]);
		}

		if ((cur_dir_parms[dir_sw].sel_fqua == 0) &&
				cur_dir_cont[dir_sw][i]->file_type)
	{
		k=k-17;

		sprintf(fstat_str,"%*d-%02d-%04d %02d:%02d:%02d",k,
					cur_dir_cont[dir_sw][i]->file_cdt[2],
					cur_dir_cont[dir_sw][i]->file_cdt[1],
					cur_dir_cont[dir_sw][i]->file_cdt[0],
					cur_dir_cont[dir_sw][i]->file_cdt[3],
					cur_dir_cont[dir_sw][i]->file_cdt[4],
					cur_dir_cont[dir_sw][i]->file_cdt[5]);
		k=k-3;
	}
	}

	if (cur_dir_parms[dir_sw].sel_fqua == 0)
		switch (cur_dir_cont[dir_sw][i]->file_type)
	{
		case	(-3):
				strcpy(fsize_str,vtfm_bgt[25]);
				break;
		case	(-2):
		case	(-1):
				strcpy(fsize_str,vtfm_bgt[19]);
				break;
		case	0:
				strcpy(fsize_str,vtfm_bgt[18]);
				break;
		case	1:
				format_used_size(fsize_str,meta.blocks,fsm_unit);
				break;
		case	2:
				strcpy(fsize_str,vtfm_bgt[20]);

	}
	else
	{
		sprintf(fsize_str,
			"%u file",cur_dir_parms[dir_sw].sel_fqua);

		if (cur_dir_parms[dir_sw].sel_fqua != 1)
						strcat(fsize_str,"s");
		strcat(fsize_str," selected");
	}

	l=strlen(fsize_str); k=k-l; j=k; k=k/2; j%=2;
	strncpy(fstat_str+k+j,fsize_str,l);

	cre_s_str_desc(fstat_str);
	SMG$PUT_LINE(&cur_dir_w[dir_sw][2].disp_id,&s_str_desc);
}

void set_file_selp(dir_sw)
int	dir_sw;
{
	int	i,
		a_col=1;

	char	selp_char[2]={'\0','\0'};

	i=cur_dir_parms[dir_sw].dir_cpos;

	if (cur_dir_cont[dir_sw][i]->file_type >= 0)
	{
		if (cur_dir_cont[dir_sw][i]->file_selp == ' ')
		{
			cur_dir_cont[dir_sw][i]->file_selp='*';
			cur_dir_parms[dir_sw].sel_fqua++;
		}
		else
		{
			cur_dir_cont[dir_sw][i]->file_selp=' ';
			cur_dir_parms[dir_sw].sel_fqua--;
		}

		if (pan_orient)
		{
			struct detail_panel *d=&details[dir_sw];
			int pos=d->item[i].position;
			if (pos<cur_dir_parms[dir_sw].dir_fqua)
				cur_dir_parms[dir_sw].dir_cpos=d->order[pos+1];
			draw_details(dir_sw);
			file_bar_on(dir_sw);
			return;
		}

		selp_char[0]=cur_dir_cont[dir_sw][i]->file_selp;

		cre_s_str_desc(selp_char);
		SMG$PUT_CHARS(&cur_dir_w[dir_sw][1].disp_id,&s_str_desc,
				&cur_dir_parms[dir_sw].dir_wpos,&a_col,
				&ERASE_FLAG,&SMG$M_NORMAL,&SMG$M_REVERSE);

		if (i < cur_dir_parms[dir_sw].dir_fqua)
					next_dir_file(dir_sw);
		else
		{
			disp_file_stat(dir_sw);
			file_bar_on(dir_sw);
		}
	}
	else
		ring_bell(1);
}

void prev_dir_page(dir_sw,pf1_sw)
int	dir_sw,
	pf1_sw;
{
	int	i,
		j,
		scr_cnt,
		xpos,
		ypos,
		a_row=1,
		a_col=1;

	if (pan_orient) { move_detail(dir_sw,-1,1,pf1_sw); return; }

	if (cur_dir_parms[dir_sw].dir_cpos >=
			cur_dir_parms[dir_sw].dir_wpos)
	{
		file_bar_off(dir_sw);

		scr_cnt=0;

		do
		{
			scr_cnt++;
			xpos=cur_dir_parms[dir_sw].dir_cpos-
				cur_dir_parms[dir_sw].dir_wpos+1-scr_cnt;
		}
		while ((xpos > 0) && (scr_cnt <
				cur_dir_w[dir_sw][1].row_qua));

		SMG$SCROLL_DISPLAY_AREA(&cur_dir_w[dir_sw][1].disp_id,
						&a_row,&a_col,
						&cur_dir_w[dir_sw][1].row_qua,
						&cur_dir_w[dir_sw][1].col_qua,
						&SMG$M_DOWN,&scr_cnt);

		SMG$SET_CURSOR_ABS(&cur_dir_w[dir_sw][1].disp_id,
							&a_row,&a_col);
	pf1_sw++; pf1_sw%=2;

	for (i=1; i <= scr_cnt; i++)
			disp_ext_fspec(dir_sw,xpos*pf1_sw+i-1);

	pf1_sw++; pf1_sw%=2;

	if (pf1_sw)
	{
		cur_dir_parms[dir_sw].dir_wpos=1;
		cur_dir_parms[dir_sw].dir_cpos=0;
		disp_file_stat(dir_sw);
	}
	else
	{
		ypos=xpos+cur_dir_w[dir_sw][1].row_qua-1;

		if (ypos < cur_dir_parms[dir_sw].dir_cpos)
		{
			cur_dir_parms[dir_sw].dir_wpos=
					cur_dir_w[dir_sw][1].row_qua;
			cur_dir_parms[dir_sw].dir_cpos=ypos;
			disp_file_stat(dir_sw);
		}
		else cur_dir_parms[dir_sw].dir_wpos=
				cur_dir_parms[dir_sw].dir_wpos+scr_cnt;
	}
		file_bar_on(dir_sw);
	}
	else if (cur_dir_parms[dir_sw].dir_cpos > 0)
	{
		file_bar_off(dir_sw);
		cur_dir_parms[dir_sw].dir_wpos=1;
		cur_dir_parms[dir_sw].dir_cpos=0;
		disp_file_stat(dir_sw);
		file_bar_on(dir_sw);
	}
	else
		ring_bell(1);
}

void next_dir_page(dir_sw,pf1_sw)
int	dir_sw,
	pf1_sw;
{
	int	i,
		j,
		scr_cnt,
		xpos,
		ypos,
		a_row=1,
		a_col=1;

	if (pan_orient) { move_detail(dir_sw,1,1,pf1_sw); return; }

	if (cur_dir_parms[dir_sw].dir_fqua >
		(cur_dir_parms[dir_sw].dir_cpos+
			cur_dir_w[dir_sw][1].row_qua-
				cur_dir_parms[dir_sw].dir_wpos))
	{
		file_bar_off(dir_sw);

		scr_cnt=0;

		do
		{
			scr_cnt++;
			xpos=cur_dir_parms[dir_sw].dir_cpos+
				cur_dir_w[dir_sw][1].row_qua-
				cur_dir_parms[dir_sw].dir_wpos+scr_cnt;
		}
		while ((xpos < cur_dir_parms[dir_sw].dir_fqua) &&
				(scr_cnt < cur_dir_w[dir_sw][1].row_qua));

		SMG$SCROLL_DISPLAY_AREA(&cur_dir_w[dir_sw][1].disp_id,
						&a_row,&a_col,
						&cur_dir_w[dir_sw][1].row_qua,
						&cur_dir_w[dir_sw][1].col_qua,
						&SMG$M_UP,&scr_cnt);

		a_row=cur_dir_w[dir_sw][1].row_qua-scr_cnt+1;

		SMG$SET_CURSOR_ABS(&cur_dir_w[dir_sw][1].disp_id,
							&a_row,&a_col);

	for (i=scr_cnt; i >= 1; i--) disp_ext_fspec(dir_sw,
		xpos+(cur_dir_parms[dir_sw].dir_fqua-xpos)*pf1_sw-i+1);

	if (pf1_sw)
	{
		cur_dir_parms[dir_sw].dir_wpos=
					cur_dir_w[dir_sw][1].row_qua;
		cur_dir_parms[dir_sw].dir_cpos=
					cur_dir_parms[dir_sw].dir_fqua;
		disp_file_stat(dir_sw);
	}
	else
	{
		ypos=xpos-cur_dir_w[dir_sw][1].row_qua+1;

		if (ypos > cur_dir_parms[dir_sw].dir_cpos)
		{
			cur_dir_parms[dir_sw].dir_wpos=1;
			cur_dir_parms[dir_sw].dir_cpos=ypos;
			disp_file_stat(dir_sw);
		}
		else cur_dir_parms[dir_sw].dir_wpos=
				cur_dir_parms[dir_sw].dir_wpos-scr_cnt;
	}
		file_bar_on(dir_sw);
	}
	else if (cur_dir_parms[dir_sw].dir_cpos <
					cur_dir_parms[dir_sw].dir_fqua)
	{
		file_bar_off(dir_sw);
		cur_dir_parms[dir_sw].dir_wpos=
					cur_dir_parms[dir_sw].dir_fqua-
					cur_dir_parms[dir_sw].dir_cpos+
					cur_dir_parms[dir_sw].dir_wpos;
		cur_dir_parms[dir_sw].dir_cpos=
					cur_dir_parms[dir_sw].dir_fqua;
		disp_file_stat(dir_sw);
		file_bar_on(dir_sw);
	}
	else
		ring_bell(1);
}

void erase_dir_w(dir_sw)
int	dir_sw;
{
	int	i;

	for (i=1; i <= 2; i++)
		SMG$ERASE_DISPLAY(&cur_dir_w[dir_sw][i].disp_id);
}

void cr_key_handler(dir_sw)
int	dir_sw;
{
	int	i,
		l,
		file_type,
		a_row=1,
		a_col=1;

	char	file_spec[800],
		*fspec;

	i=(-1);

	do
		i++;
	while (command_line[i] == ' ');

	if (command_line[i])
			spawn_proc(dir_sw,1);
	else
	{
		i=cur_dir_parms[dir_sw].dir_cpos;
		file_type=cur_dir_cont[dir_sw][i]->file_type;

	switch (file_type)
	{
	case	(-2):
	case	(-1):
	case	   2:
			PERF(perf_begin(file_type==2 ? "EnterDir" : "ParentDir"));
			if (file_type != 2)
		{
			fspec=cur_dir_parms[dir_sw].dir_spec;
			fspec=fspec+dir_last_point_pos(fspec);
			fspec++; strcpy(file_spec,fspec);
			fspec--; strcpy(fspec,"]");
			fspec=file_spec+strlen(file_spec)-1;
			*fspec='\0';
		}
		else
		{
			l=strlen(cur_dir_parms[dir_sw].dir_spec);
			cur_dir_parms[dir_sw].dir_spec[l-1]='.';

			sys_file_scan(cur_dir_cont[dir_sw][i]->file_spec);

			strcat(strcat(cur_dir_parms[dir_sw].dir_spec,
						fspec_item[4].name),"]");
			strcpy(file_spec,"");
		}
			set_def_dir(cur_dir_parms[dir_sw].dir_spec);
			strcpy(cur_dir_parms[dir_sw].find_spec,vtfm_bgt[47]);
			strcat(file_spec,vtfm_bgt[49]);
			restore_dir_cont(dir_sw,file_spec,0);
				return;
	case	1:
			sys_file_scan(cur_dir_cont[dir_sw][i]->file_spec);

			str_toupper(fspec_item[5].name);

			switch (lookup_action(fspec_item[5].name))
			{
			case ENTER_VIEW:
				view_file(dir_sw);
				return;
			case ENTER_EDIT:
				edit_file(dir_sw);
				return;
			case ENTER_RUN:
				strcpy(command_line,vtfm_bgt[52]);
				break;
			case ENTER_EXEC:
				strcpy(command_line,"@");
				break;
			default:
				return;
			}

			strcat(command_line,
					cur_dir_parms[dir_sw].dir_spec);
			strcat(command_line,
					cur_dir_cont[dir_sw][i]->file_spec);
			spawn_proc(dir_sw,1);
				return;
	}
		ring_bell(1);
	}
}

void refresh_screen()
{
	int	save_disp_id,
		curs_disp_id,
		x_row,
		x_col;

	SMG$FIND_CURSOR_DISPLAY(&pstb_id,&curs_disp_id);

	SMG$RETURN_CURSOR_POS(&curs_disp_id,&x_row,&x_col);

	SMG$ERASE_PASTEBOARD(&pstb_id);

	SMG$SAVE_PHYSICAL_SCREEN(&pstb_id,&save_disp_id);

	SMG$RESTORE_PHYSICAL_SCREEN(&pstb_id,&save_disp_id);

	SMG$DELETE_VIRTUAL_DISPLAY(&save_disp_id);

	SMG$SET_CURSOR_ABS(&curs_disp_id,&x_row,&x_col);
}

static void unpaste_panels(void)
{
	int i,j;

	update_edges(1);

	for (i=0;i<2;i++)
	{
		if (single_panel() && i!=oper_dir) continue;
		for (j=0;j<3;j++)
			SMG$UNPASTE_VIRTUAL_DISPLAY(&cur_dir_w[i][j].disp_id,&pstb_id);
	}
}

static void show_panel_layout(void)
{
	int i,j;

	for (i=0; i <= 1; i++)
	{
		for (j=1; j <= 2; j++)
			SMG$CHANGE_VIRTUAL_DISPLAY(&cur_dir_w[i][j].disp_id,
						&cur_dir_w[i][j].row_qua,
						&cur_dir_w[i][j].col_qua,
						&SMG$M_BORDER,&SMG$M_NORMAL);

		SMG$CHANGE_VIRTUAL_DISPLAY(&cur_dir_w[i][0].disp_id,
					&cur_dir_w[i][0].row_qua,
					&cur_dir_w[i][0].col_qua,
					&NO_BORDER,
					&(SMG$M_REVERSE|SMG$M_BOLD));
	}

	if (pan_orient)
	{
		for (i=0;i<2;i++)
		{
			if (single_panel() && i!=oper_dir) continue;
			erase_dir_w(i);
			panel_header(i);
		}
		paste_dir_w();
		update_edges(0);
		SMG$FLUSH_BUFFER(&pstb_id);
		draw_details(oper_dir);
		draw_details(1-oper_dir);
	}
	else
	{
		disp_dir_cont(0);
		disp_dir_cont(1);
		paste_dir_w();
	}
	file_bar_on(oper_dir);
}

static void apply_full_layout(void)
{
	int i,j;

	memcpy(split_dir_w,cur_dir_w,sizeof split_dir_w);
	/* Borrow the full height from the stored side-by-side layout. */
	for (i=0;i<2;i++)
		for (j=0;j<3;j++)
		{
			cur_dir_w[i][j].row_qua=cur_dir_w[i+2][j].row_qua;
			cur_dir_w[i][j].s_row=cur_dir_w[i+2][j].s_row;
		}
}

static void restore_split_layout(void)
{
	memcpy(cur_dir_w,split_dir_w,sizeof split_dir_w);
}

static void toggle_full_panel(void)
{
	file_bar_off(oper_dir);
	unpaste_panels();
	full_panel=!full_panel;
	if (full_panel) apply_full_layout();
	else
	{
		clear_order(oper_dir);
		restore_split_layout();
	}
	show_panel_layout();
}

void rotate_dir_w(unpst_dir_sw)
int	unpst_dir_sw;
{
	int	i,
		j,
		k;

	if (unpst_dir_sw)
	{
		file_bar_off(oper_dir);

		unpaste_panels();
		if (single_panel())
		{
			details[oper_dir].key=details[oper_dir].direction=0;
			restore_split_layout();
		}

		pan_orient=(pan_orient+1)%2;
		/* Compact mode reads individual timestamps independently. */
		details[0].ready=details[1].ready=0;

		SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
	}

	for (i=0; i <= 1; i++)
		for (j=0; j <= 2; j++)
		{
			k=cur_dir_w[i][j].row_qua;
				cur_dir_w[i][j].row_qua=
					cur_dir_w[i+2][j].row_qua;
				cur_dir_w[i+2][j].row_qua=k;
			k=cur_dir_w[i][j].col_qua;
				cur_dir_w[i][j].col_qua=
					cur_dir_w[i+2][j].col_qua;
				cur_dir_w[i+2][j].col_qua=k;
			k=cur_dir_w[i][j].s_row;
				cur_dir_w[i][j].s_row=
					cur_dir_w[i+2][j].s_row;
				cur_dir_w[i+2][j].s_row=k;
			k=cur_dir_w[i][j].s_col;
				cur_dir_w[i][j].s_col=
					cur_dir_w[i+2][j].s_col;
				cur_dir_w[i+2][j].s_col=k;
		}

	if (single_panel()) apply_full_layout();
	show_panel_layout();
}

int fspec_compare(x_fspec,y_fspec)
char	*x_fspec,	/* \0-terminated string */
	*y_fspec;	/* \0-terminated string */
{
	int	x_flen,
		y_flen,
		min_flen,
		UCS2_sw=0;

	char	x_acp_fspec[800],
		y_acp_fspec[800];

	if (strstr(x_fspec,"^U") || strstr(y_fspec,"^U")) UCS2_sw=1;

	x_flen=fspec_for_cmp(x_fspec,x_acp_fspec,UCS2_sw);
	y_flen=fspec_for_cmp(y_fspec,y_acp_fspec,UCS2_sw);

	min_flen=((x_flen < y_flen) ? x_flen : y_flen);

	return memcmp(x_acp_fspec,y_acp_fspec,min_flen);
}

void find_dir_cpos(dir_sw,fspec)
char	*fspec;			/* \0-terminated string */
int	dir_sw;
{
	int	i,
		j,
		s_cpos=(-1),
		f_cpos,
		fver_nbr,
		fver_nbr_i,
		fspec_cmp;

	char	file_name[800],
		fname[800];

	cur_dir_parms[dir_sw].dir_cpos=0;

	if (strcmp(fspec,vtfm_bgt[49]) &&
			cur_dir_parms[dir_sw].dir_fqua)
	{
		i=cur_dir_parms[dir_sw].dir_fqua-
				cur_dir_parms[dir_sw].ord_fqua+1;

		sys_file_scan(fspec);

		if (strcmp(fspec_item[5].name,vtfm_bgt[26]) == 0)
		{
			if (cur_dir_cont[dir_sw][0]->file_type >= 0)
			{
				if (i > 0) s_cpos=0;
			}
			else
			{
				if (i > 1) s_cpos=1;
			}
				f_cpos=i-1;
		}
		else
		{
			if (cur_dir_parms[dir_sw].ord_fqua)
			{
				s_cpos=i;
				f_cpos=cur_dir_parms[dir_sw].dir_fqua;
			}
			else
				cur_dir_parms[dir_sw].dir_cpos=
					cur_dir_parms[dir_sw].dir_fqua;
		}

		if (s_cpos < 0) return;

		strcat(strcpy(file_name,fspec_item[4].name),
						fspec_item[5].name);

		fver_nbr=atoi(fspec_item[6].name+1);

		fspec_toupper(file_name);

		while (s_cpos < f_cpos)
		{
			i=(f_cpos-s_cpos+1)/2; i=s_cpos-1+i;

			sys_file_scan(cur_dir_cont[dir_sw][i]->file_spec);

			strcat(strcpy(fname,fspec_item[4].name),
							fspec_item[5].name);

			fver_nbr_i=atoi(fspec_item[6].name+1);

			fspec_toupper(fname);

			fspec_cmp=fspec_compare(file_name,fname);

			if (fspec_cmp < 0)
					f_cpos=i;
			else
				if (fspec_cmp > 0)
						s_cpos=i+1;
			else
			{
				if (fver_nbr >= fver_nbr_i)
							f_cpos=i;
				else
					s_cpos=i+1;
			}
		}

		cur_dir_parms[dir_sw].dir_cpos=f_cpos;

		sys_file_scan(cur_dir_cont[dir_sw][f_cpos]->file_spec);

		strcat(strcpy(fname,fspec_item[4].name),
						fspec_item[5].name);

		fver_nbr_i=atoi(fspec_item[6].name+1);

		fspec_toupper(fname);

		fspec_cmp=fspec_compare(file_name,fname);

		if (fspec_cmp < 0)
		{
			if (f_cpos > 0)
				cur_dir_parms[dir_sw].dir_cpos--;
		}
		else
			if (fspec_cmp > 0)
		{
			if (f_cpos < cur_dir_parms[dir_sw].dir_fqua)
					cur_dir_parms[dir_sw].dir_cpos++;
		}
	}
}

void dspec_toupper(dir_spec)
char	*dir_spec;		/* \0-terminated string */
{
	char	x_dir_spec[3200],
		fname[800],
		*s_pos,
		*c_pos;

	c_pos=strchr(dir_spec,'[');
	*c_pos='\0';
	strcat(strcpy(x_dir_spec,dir_spec),"[");
	*c_pos='[';
	c_pos++; s_pos=c_pos;

	while ((*c_pos != ']') ||
		((*c_pos == ']') && (*(c_pos-1) == '^')))
			if ((*c_pos == '.') && (*(c_pos-1) != '^'))
			{
				*c_pos='\0';
				strcpy(fname,s_pos);
				*c_pos='.';
				fspec_toupper(fname);
				strcat(strcat(x_dir_spec,fname),".");
				c_pos++; s_pos=c_pos;
			}
			else
				c_pos++;

	*c_pos='\0';
	strcpy(fname,s_pos);
	*c_pos=']';
	fspec_toupper(fname);
	strcat(strcat(x_dir_spec,fname),"]");

	strcpy(dir_spec,x_dir_spec);
}

/* Full refresh after a file operation or Ctrl+R preserves both cursors
 * and selections. Navigation only replaces the requested panel. */
static void reload_both(int dir_sw,char *file_spec)
{
	int i,j,k,m,alt_dir;
	char dir_name[3200],dname[3200];

	for (i=0;i<2;i++)
	{
		old_dir_parms[i]=cur_dir_parms[i];
		for (j=0;j<=cur_dir_parms[i].dir_fqua;j++)
			old_dir_cont[i][j]=cur_dir_cont[i][j];
	}

	read_dir(dir_sw);
	cur_dir_parms[dir_sw].dir_cpos=0;

	if (strlen(file_spec))
		find_dir_cpos(dir_sw,file_spec);
	else
	{
		i=old_dir_parms[dir_sw].dir_cpos;

		if (old_dir_cont[dir_sw][i]->file_type >= 0)
			find_dir_cpos(dir_sw,
				old_dir_cont[dir_sw][i]->file_spec);
	}

	alt_dir=(dir_sw+1)%2;

	strcpy(dir_name,cur_dir_parms[dir_sw].dir_spec);
	strcpy(dname,cur_dir_parms[alt_dir].dir_spec);
	dspec_toupper(dir_name);
	dspec_toupper(dname);

	if (fspec_compare(dir_name,dname) == 0)
	{
		strcpy(dir_name,cur_dir_parms[dir_sw].find_spec);
		strcpy(dname,cur_dir_parms[alt_dir].find_spec);
		fspec_toupper(dir_name);
		fspec_toupper(dname);

		if (fspec_compare(dir_name,dname) == 0)
						dup_dir_cont(dir_sw);
		else
			read_dir(alt_dir);
	}
	else
		read_dir(alt_dir);

	i=old_dir_parms[alt_dir].dir_cpos;
	cur_dir_parms[alt_dir].dir_cpos=0;

	if (old_dir_cont[alt_dir][i]->file_type >= 0)
		find_dir_cpos(alt_dir,old_dir_cont[alt_dir][i]->file_spec);

	for (i=0; i <= 1; i++)
	{
		if (old_dir_parms[i].sel_fqua)
		{
			k=cur_dir_parms[i].dir_cpos;
			for (j=0;j<=old_dir_parms[i].dir_fqua;j++)
			{
				if (old_dir_cont[i][j]->file_selp!='*') continue;
				strcpy(dname,old_dir_cont[i][j]->file_spec);
				find_dir_cpos(i,dname);
				m=cur_dir_parms[i].dir_cpos;
				if (cur_dir_cont[i][m]->file_type<0) continue;
				strcpy(dir_name,cur_dir_cont[i][m]->file_spec);
				fspec_toupper(dir_name);
				fspec_toupper(dname);
				if (fspec_compare(dir_name,dname)==0)
				{
					cur_dir_cont[i][m]->file_selp='*';
					cur_dir_parms[i].sel_fqua++;
				}
			}
			cur_dir_parms[i].dir_cpos=k;
		}
		free_dir_memory(0,i);
	}
}

void restore_dir_cont(dir_sw,file_spec,copy_sw)
char *file_spec;
int dir_sw,copy_sw;
{
	int i,panel;
	if (!copy_sw && !*file_spec) return;
	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
	if (copy_sw)
		reload_both(dir_sw,file_spec);
	else
	{
		free_dir_memory(1,dir_sw);
		read_dir(dir_sw);
		find_dir_cpos(dir_sw,file_spec);
	}

	for (i=0;i<(copy_sw ? 2 : 1);i++)
	{
		panel=i ? 1-dir_sw : dir_sw;
		if (single_panel() && panel!=oper_dir) continue;
		/* Keep the old listing visible during a slow in-place refresh.
		 * draw_details clears it when the replacement is ready. */
		if (!pan_orient || !copy_sw) erase_dir_w(panel);
		disp_dir_cont(panel);
	}
	file_bar_on(oper_dir);
	SMG$SET_KEYPAD_MODE(&keyb_id,&1);
}


/* RGB is written outside SMG. Redraw even unchanged cells, including
 * blanks, before waiting for input. Paint the upper display last. */
static void redraw_dialog(int *base,int *overlay)
{
	if (!colors_enabled) return;
	SMG$INVALIDATE_DISPLAY(base);
	if (overlay) SMG$INVALIDATE_DISPLAY(overlay);
}

void disp_mess(mess_did_pp,title_str,text_str,s_row,s_col)
char	*title_str,		/* \0-terminated string */
	*text_str;		/* \0-terminated string */
int	*mess_did_pp,
	s_row,
	s_col;
{
	int	l,
		mess_cq,
		a_col,
		curs_disp_id,
		x_row,
		x_col;

	struct
	{
		char	entry_str[96];
	}
		entry_list[2];

	if (strlen(text_str))
	{
		SMG$FIND_CURSOR_DISPLAY(&pstb_id,&curs_disp_id);

		SMG$RETURN_CURSOR_POS(&curs_disp_id,&x_row,&x_col);

		mess_cq=strlen(title_str);

		if (mess_cq > (term_col_qua-4))
				mess_cq=term_col_qua-4;

		strncpy(entry_list[0].entry_str,title_str,mess_cq);
		entry_list[0].entry_str[mess_cq]='\0';

		l=strlen(text_str);

		if (l > (term_col_qua-4)) l=term_col_qua-4;

		if (l > mess_cq) mess_cq=l;

		strncpy(entry_list[1].entry_str,text_str,l);
		entry_list[1].entry_str[l]='\0';

		mess_cq=mess_cq+2;

		SMG$CREATE_VIRTUAL_DISPLAY(&3,&mess_cq,
				mess_did_pp,&SMG$M_BORDER,&SMG$M_REVERSE);

		disp_w_label(*mess_did_pp,
			entry_list[0].entry_str,SMG$K_BOTTOM,2);

		a_col=str_centr_pos(mess_cq,entry_list[1].entry_str);

		SMG$SET_CURSOR_ABS(mess_did_pp,&2,&a_col);
		cre_s_str_desc(entry_list[1].entry_str);
		SMG$PUT_LINE(mess_did_pp,&s_str_desc);

		SMG$PASTE_VIRTUAL_DISPLAY(mess_did_pp,
					&pstb_id,&s_row,&s_col);

		redraw_dialog(mess_did_pp,NULL);
		SMG$SET_CURSOR_ABS(&curs_disp_id,&x_row,&x_col);
		if (has_color(C_POPUP)) color_popup(*mess_did_pp,s_row,s_col,3,mess_cq);
		else if (colors_enabled) SMG$FLUSH_BUFFER(&pstb_id);
	}
}

void spawn_proc(dir_sw,spawn_str_sw)
int	dir_sw,
	spawn_str_sw;		/* 0 - GotoVMS, 1 - comm_str */
{
	int	i,
		j,
		save_disp_id,
		spn_ret_st;

	char	sysmsg_text[1000],
		spawn_comm_str[MAX_COMM_LEN]={'$','\0'};

	if (spawn_str_sw)
	{
		SMG$ERASE_DISPLAY(&comm_w);
		SMG$SET_CURSOR_ABS(&comm_w,&1,&1);
	}

	SMG$ERASE_PASTEBOARD(&pstb_id);

	SMG$SAVE_PHYSICAL_SCREEN(&pstb_id,&save_disp_id);

	set_term_pasthru(0);

	CURSOR_TO_HOME;

	if (spawn_str_sw)
	{
		strcat(spawn_comm_str,command_line);

		remember_command(command_line);
		command_line[0]='\0';
		comm_cpos=0; comm_col=1;
		comm_stack_cpos=0;
		i=strlen(spawn_comm_str);

		do
			i--;
		while (spawn_comm_str[i] == ' ');

		spawn_comm_str[i+1]='\0';
		i=0;

		do
			i++;
		while (spawn_comm_str[i] == ' ');

		j=0;

		do
		{
			j++;
			spawn_comm_str[j]=spawn_comm_str[i+j-1];
		}
		while (spawn_comm_str[i+j-1] != '\0');

		printf("%s%s%s\n",comm_prompt,spawn_comm_str+1,"...");

		cre_s_str_desc(spawn_comm_str);
		spn_ret_st=LIB$SPAWN(&s_str_desc);
	}
	else
	{
		printf("%s %s%s\n",vtfm_bgt[28],vtfm_bgt[79],"...");

		cre_s_str_desc(comm_prompt);
		spn_ret_st=LIB$SPAWN(0,0,0,0,0,0,0,0,0,0,&s_str_desc);
	}

#ifdef NAML
	SYS$SET_PROCESS_PROPERTIESW(0,0,0,
			PPROP$C_PARSE_STYLE_TEMP,PARSE_STYLE$C_EXTENDED,0);
#endif

	INST_LAT_FONT;

	if (spn_ret_st != SS$_NORMAL)
	{
		get_sysmsg(spn_ret_st,sysmsg_text);

		printf("\n%s\n",sysmsg_text);
	}

	set_term_pasthru(1);
	PAK_MESS;

	SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

	set_term_row_col();

	SMG$RESTORE_PHYSICAL_SCREEN(&pstb_id,&save_disp_id);

	SMG$DELETE_VIRTUAL_DISPLAY(&save_disp_id);

	if (spn_ret_st == SS$_NORMAL)
			restore_dir_cont(dir_sw,"",1);
}

void cok_bar_on(cok_did_pp,bar_col,bar_width)
int	*cok_did_pp,
	bar_col,
	bar_width;
{
	SMG$SET_CURSOR_ABS(cok_did_pp,&4,&bar_col);
	SMG$CHANGE_RENDITION(cok_did_pp,&4,&bar_col,
			&1,&bar_width,&SMG$M_NORMAL,&SMG$M_REVERSE);
}

void cok_bar_off(cok_did_pp,bar_col,bar_width)
int	*cok_did_pp,
	bar_col,
	bar_width;
{
	SMG$CHANGE_RENDITION(cok_did_pp,&4,&bar_col,&1,&bar_width);
}

/* PuTTY / VT200, 7-bit control sequences in dialogs.
 * No IO$M_ESCAPE: Esc alone must reach us before the next key.
 * Zero terminator mask: even CR is returned as data.
 */
/* Only the byte following ESC needs a short disambiguation delay. */
#define VFM_KEY_ESC 27
#define VFM_KEY_CTRL_RBRACKET 29  /* Ctrl+] */
#define VTFM_ESC_WAIT_MS 60

static int dialog_byte(unsigned short chan,int timed)
{
	unsigned int mask[2]={0,0};
	unsigned short iosb[4]={0,0,0,0};
	unsigned char data[8]={0};
	unsigned int func=IO$_READVBLK|IO$M_NOECHO|IO$M_NOFILTR;
	int status;

	if (timed) func|=IO$M_TIMED;
	status=SYS$QIOW(0,chan,func,iosb,0,0,data,1,
			timed==2 ? 0 : 1,mask,0,0);
	if (!(status & 1)) return -2;
	if (timed && iosb[0]==SS$_TIMEOUT && iosb[1]==0) return -1;
	if (!(iosb[0] & 1) && iosb[0]!=SS$_TIMEOUT) return -2;
	return data[0];
}

/* P3=0 polls typeahead. Only wait if the prefix is not queued.
 * Once CSI/SS3 has started keep the longer inter-byte timeout. */
static int dialog_prefix(unsigned short chan)
{
	int c=dialog_byte(chan,2);
	if (c!=-1) return c;
	if (usleep(VTFM_ESC_WAIT_MS*1000u)!=0)
		return dialog_byte(chan,1);
	return dialog_byte(chan,2);
}

/* Consume a whole CSI or SS3 key, never treating a function-key
 * suffix as input text or as confirmation of an operation. */
static int dialog_key(unsigned short chan)
{
	int c,prefix,n;

	c=dialog_byte(chan,0);
	if (c!=VFM_KEY_ESC) return c;
	prefix=dialog_prefix(chan);
	if (prefix==-1) return VFM_KEY_ESC;
	if (prefix<0) return -2;
	if (prefix!='[' && prefix!='O') return VFM_KEY_ESC;

	for (n=0;n<32;n++)
	{
		c=dialog_byte(chan,1);
		if (c<0) return c;
		if (c>=0x40 && c<=0x7e) break;
		if (c<0x20 || c>0x3f) return -1;
	}
	if (n==32) return -1;
	if (prefix=='O' && c=='M') return SMG$K_TRM_CR;
	if (prefix=='O' && c=='S') return SMG$K_TRM_PF4;
	switch (c)
	{
	case 'A': return SMG$K_TRM_UP;
	case 'B': return SMG$K_TRM_DOWN;
	case 'C': return SMG$K_TRM_RIGHT;
	case 'D': return SMG$K_TRM_LEFT;
	}
	return -1;
}

static void read_dialog_key(void)
{
	$DESCRIPTOR(command_dev,"SYS$COMMAND");
	unsigned short chan=0;
	int c;

	if (!(SYS$ASSIGN(&command_dev,&chan,0,0) & 1))
	{
		SMG$READ_KEYSTROKE(&keyb_id,&key_pr);
		return;
	}
	c=dialog_key(chan);
	SYS$DASSGN(chan);
	if (c==-2) c=VFM_KEY_ESC;
	key_pr=(short)c;
}

/* Direction chooser uses the same keys and button rendering as Cancel/Okay. */
static int sort_direction(int key)
{
	char *title=key=='N' ? " SORT BY NAME " :
		    key=='S' ? " SORT BY SIZE " : " SORT BY DATE AND TIME ";
	char buttons[]=" Desc   Asc   Cancel ";
	int offset[]={0,7,13},width[]={6,5,8};
	int id,row=(term_row_qua-5)/2,col=(term_col_qua-32)/2;
	int choice=0,button,result=0;

	SMG$CREATE_VIRTUAL_DISPLAY(&5,&32,&id,&SMG$M_BORDER,&SMG$M_REVERSE);
	disp_w_label(id,title,SMG$K_TOP,str_centr_pos(34,title));
	cre_s_str_desc("Select sort direction");
	SMG$PUT_CHARS(&id,&s_str_desc,&2,&6);
	cre_s_str_desc(buttons);
	SMG$PUT_CHARS(&id,&s_str_desc,&4,&6);
	SMG$PASTE_VIRTUAL_DISPLAY(&id,&pstb_id,&row,&col);
	redraw_dialog(&id,NULL);
	for (;;)
	{
		button=6+offset[choice];
		cok_bar_on(&id,button,width[choice]);
		SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		if (colors_enabled && has_color(C_POPUP))
		{
			color_popup(id,row,col,5,32);
			paint_span(C_POPUP,row+3,col+button-1,buttons+offset[choice],
				width[choice],0,1);
			flush_colors();
		}
		else SMG$FLUSH_BUFFER(&pstb_id);
		read_dialog_key();
		if (key_pr==VFM_KEY_ESC) break;
		if (key_pr==SMG$K_TRM_CR)
		{
			result=choice==0 ? -1 : choice==1 ? 1 : 0;
			break;
		}
		cok_bar_off(&id,button,width[choice]);
		switch (key_pr)
		{
		case SMG$K_TRM_LEFT:
		case SMG$K_TRM_UP: choice=(choice+2)%3; break;
		case SMG$K_TRM_HT:
		case SMG$K_TRM_RIGHT:
		case SMG$K_TRM_DOWN: choice=(choice+1)%3; break;
		}
	}
	SMG$DELETE_VIRTUAL_DISPLAY(&id);
	return result;
}

static void sort_panel(int panel,int key)
{
	struct detail_panel *d=&details[panel];
	int direction=0;

	if (!single_panel() || panel!=oper_dir) return;
	if (key=='U') key=0;
	else
	{
		direction=sort_direction(key);
		if (!direction) return;
	}
	if (d->key==key && d->direction==direction) return;
	PERF(perf_begin(key=='N' ? (direction>0 ? "NameAsc" : "NameDesc") :
		key=='D' ? (direction>0 ? "DateAsc" : "DateDesc") :
		key=='S' ? (direction>0 ? "SizeAsc" : "SizeDesc") : "Unsorted"));
	d->key=key;
	d->direction=direction;
	strcpy(d->sort_dir,cur_dir_parms[panel].dir_spec);
	layout_details(panel,1);
	draw_details(panel);
	file_bar_on(panel);
}

void cok_handler(cok_did_pp,title_str,text_str,s_row,s_col,menu_sw)
char	*title_str,		/* \0-terminated string */
	*text_str;		/* \0-terminated string */
int	*cok_did_pp,
	s_row,
	s_col,
	menu_sw;
{
	int	i,
		j,
		l,
		cok_cq,
		menu_idx=0,
		bar_col,
		menu_col,
		bar_width=8,
		curs_disp_id,
		x_row,
		x_col;

	char	*cok_menu[]=
		{
			" Cancel   Okay ",
			" Yes   No "
		};

	struct
	{
		char	entry_str[96];
	}
		entry_list[3];

	if (strlen(text_str))
	{
		SMG$FIND_CURSOR_DISPLAY(&pstb_id,&curs_disp_id);

		SMG$RETURN_CURSOR_POS(&curs_disp_id,&x_row,&x_col);

		if (menu_sw)
		{
			menu_idx=1;
			bar_width=5;
		}

		cok_cq=strlen(cok_menu[menu_idx]);
		strcpy(entry_list[2].entry_str,cok_menu[menu_idx]);

		l=strlen(title_str);
		if (l > (term_col_qua-4)) l=term_col_qua-4;
		if (l > cok_cq) cok_cq=l;
		strncpy(entry_list[0].entry_str,title_str,l);
		entry_list[0].entry_str[l]='\0';

		l=strlen(text_str);
		if (l > (term_col_qua-4)) l=term_col_qua-4;
		if (l > cok_cq) cok_cq=l;
		strncpy(entry_list[1].entry_str,text_str,l);
		entry_list[1].entry_str[l]='\0';

		cok_cq=cok_cq+2;

		SMG$CREATE_VIRTUAL_DISPLAY(&5,&cok_cq,
				cok_did_pp,&SMG$M_BORDER,&SMG$M_REVERSE);

		for (i=0; i <= 2; i++) if (i)
		{
			j=2*i;

			bar_col=str_centr_pos(cok_cq,
					entry_list[i].entry_str);

			SMG$SET_CURSOR_ABS(cok_did_pp,&j,&bar_col);
			cre_s_str_desc(entry_list[i].entry_str);
			SMG$PUT_LINE(cok_did_pp,&s_str_desc);
		}
		else
			disp_w_label(*cok_did_pp,
				entry_list[0].entry_str,SMG$K_TOP,
					str_centr_pos(cok_cq+2,
						entry_list[0].entry_str));

		SMG$PASTE_VIRTUAL_DISPLAY(cok_did_pp,
					&pstb_id,&s_row,&s_col);

		menu_col=bar_col;
		cok_bar_on(cok_did_pp,bar_col,bar_width);

		redraw_dialog(cok_did_pp,NULL);
		SMG$SET_CURSOR_ABS(&curs_disp_id,&x_row,&x_col);
		if (colors_enabled) SMG$FLUSH_BUFFER(&pstb_id);

		l=strlen(cok_menu[menu_idx]);

		do
		{
			if (has_color(C_POPUP) && colors_enabled)
			{
				color_popup(*cok_did_pp,s_row,s_col,5,cok_cq);
				/* Invert only the active button, including its padding. */
				paint_span(C_POPUP,s_row+3,s_col+bar_col-1,
					cok_menu[menu_idx]+(bar_col-menu_col),
					bar_width,0,1);
				flush_colors();
			}
			read_dialog_key();

		switch (key_pr)
		{
			case	SMG$K_TRM_CTRLR:
					refresh_screen();
					break;
			case 	SMG$K_TRM_LEFT:
			case 	SMG$K_TRM_RIGHT:
			case 	SMG$K_TRM_UP:
			case 	SMG$K_TRM_DOWN:
			case 	SMG$K_TRM_HT:
			case 	127:
					cok_bar_off(cok_did_pp,
						bar_col,bar_width);

				if (menu_sw)
				{
					if (bar_width == 5)
					{
						bar_col=bar_col+l-4;
						bar_width=4;
					}
					else
					{
						bar_col=bar_col-l+4;
						bar_width=5;
					}
				}
				else
				{
					if (bar_width == 8)
					{
						bar_col=bar_col+l-6;
						bar_width=6;
					}
					else
					{
						bar_col=bar_col-l+6;
						bar_width=8;
					}
				}
	
				cok_bar_on(cok_did_pp,bar_col,bar_width);
						break;
			case	SMG$K_TRM_CR:
				if (menu_sw)
				{
					if (bar_width == 4)
						key_pr=(-SMG$K_TRM_CR);
				}
				else
				{
					if (bar_width == 8)
						key_pr=(-SMG$K_TRM_CR);
				}
						return;
			case	VFM_KEY_ESC:
						return;
		}
			SMG$SET_CURSOR_ABS(&curs_disp_id,&x_row,&x_col);
		}
		while (1 == 1);
	}
}

void fspec_remsp(fspec)
char	fspec[];		/* \0-terminated string */
{
	int	i=(-1),
		j=0,
		m=0;

	do
	{
		i+=j+1; j=0;

		if (fspec[i] != ' ')
		{
			if ((fspec[i] == '^') &&
					(fspec[i+1] == ' '))
			{
				if (i > m)
				{
					fspec[m]=fspec[i];
					fspec[m+1]=fspec[i+1];
				}
					j=1;
			}
			else
				if (i > m)
					fspec[m]=fspec[i];

			m+=j+1;
		}
	}
	while (fspec[i]);
}

/* Insert the root directory as one edit, preserving the text after the cursor. */
static void insert_root_dir(char *text,int capacity,int *pos,int *col,
			    int display,int row,int width)
{
	static const char root[]="[000000]";
	int len=strlen(text),n=sizeof root-1,first=1;

	if (len+n>=capacity)
	{
		ring_bell(1);
		return;
	}
	memmove(text+*pos+n,text+*pos,len-*pos+1);
	memcpy(text+*pos,root,n);
	*pos+=n;
	*col+=n;
	if (*col>width) *col=width;

	cre_s_str_desc(text+(*pos-*col+1));
	if (s_str_desc.dsc$w_length>width) s_str_desc.dsc$w_length=width;
	SMG$PUT_CHARS(&display,&s_str_desc,&row,&first);
}

void input_w_line(disp_id,line_nbr,text_str,buf_len)
char	text_str[];		/* \0-terminated string */
int	disp_id,
	line_nbr,
	buf_len;
{
	int	i=0,
		j,
		k,
		col_qua=0,
		cur_col=1,
		cur_pos=0,
		curs_disp_id,
		x_row,
		x_col;

	char	ins_char[2]={'\0','\0'},
		*str_p;

	SMG$GET_DISPLAY_ATTR(&disp_id,&i,&col_qua);

	if ((line_nbr > 0) && (line_nbr <= i) &&
		(col_qua > 0) && (col_qua < buf_len))
	{
		SMG$FIND_CURSOR_DISPLAY(&pstb_id,&curs_disp_id);
		SMG$RETURN_CURSOR_POS(&curs_disp_id,&x_row,&x_col);

		SMG$DELETE_CHARS(&disp_id,&col_qua,&line_nbr,&1);
		SMG$SET_CURSOR_ABS(&disp_id,&line_nbr,&1);

		cre_s_str_desc(text_str);
		SMG$PUT_LINE(&disp_id,&s_str_desc);

		SMG$SET_CURSOR_ABS(&disp_id,&line_nbr,&1);

	do
	{
		color_file_line(disp_id,2);
		read_dialog_key();

		switch (key_pr)
		{
		case	VFM_KEY_CTRL_RBRACKET:
				insert_root_dir(text_str,buf_len,&cur_pos,&cur_col,
						disp_id,line_nbr,col_qua);
					break;

		case	SMG$K_TRM_CTRLH:
				if (cur_pos == 0)
					ring_bell(1);
				else
				{
					if (cur_pos > (cur_col-1))
					{
						SMG$SET_CURSOR_ABS(&disp_id,
								&line_nbr,&1);

						cre_s_str_desc(text_str);
						SMG$PUT_LINE(&disp_id,
								&s_str_desc);
					}
						cur_pos=0; cur_col=1;
				}
					break;

		case	SMG$K_TRM_CTRLE:
				if (text_str[cur_pos] == '\0')
					ring_bell(1);
				else
				{
					i=strlen(text_str);

					if ((i-cur_pos) <
						(col_qua-(cur_col-1)))
							cur_col=cur_col+
								(i-cur_pos);
					else
					{
						str_p=text_str+
							(i-(col_qua-1));

						SMG$SET_CURSOR_ABS(&disp_id,
								&line_nbr,&1);

						cre_s_str_desc(str_p);
						SMG$PUT_LINE(&disp_id,
								&s_str_desc);

						cur_col=col_qua;
					}
						cur_pos=i;
				}
					break;

		case	SMG$K_TRM_CTRLU:
				if (cur_pos == 0)
					ring_bell(1);
				else
				{
					i=strlen(text_str);

					for (j=cur_pos; j <= i; j++)
						text_str[j-cur_pos]=
								text_str[j];

					SMG$SET_CURSOR_ABS(&disp_id,
								&line_nbr,&1);

					cre_s_str_desc(text_str);
					SMG$PUT_LINE(&disp_id,&s_str_desc);

					cur_pos=0; cur_col=1;
				}
					break;

		case	SMG$K_TRM_CTRLX:
				text_str[0]='\0'; cur_pos=0; cur_col=1;

				SMG$DELETE_CHARS(&disp_id,&col_qua,
								&line_nbr,&1);
					break;

		case	SMG$K_TRM_LEFT:
				if (cur_pos > 0)
			{
				cur_pos--;

			if (cur_col > 1)
					cur_col--;
			else
			{
				ins_char[0]=text_str[cur_pos];

				cre_s_str_desc(ins_char);
				SMG$INSERT_CHARS(&disp_id,&s_str_desc,
								&line_nbr,&1);
			}
			}
			else
				ring_bell(1);
					break;

		case	SMG$K_TRM_RIGHT:
				if (text_str[cur_pos] != '\0')
			{
				cur_pos++;

			if (cur_col < col_qua)
					cur_col++;
			else
			{
				ins_char[0]=text_str[cur_pos];

				SMG$DELETE_CHARS(&disp_id,&1,&line_nbr,&1);

				cre_s_str_desc(ins_char);
				SMG$INSERT_CHARS(&disp_id,&s_str_desc,
							&line_nbr,&col_qua);
			}
			}
			else
				ring_bell(1);
					break;

		case	127:				/* DEL-key */
				if (cur_pos > 0)
			{
				i=cur_pos;

				do
				{
					text_str[i-1]=text_str[i];
					i++;
				}
				while (text_str[i-1] != '\0');

				cur_pos--;

			if (cur_col > 1)
			{
				cur_col--;

				SMG$DELETE_CHARS(&disp_id,&1,
							&line_nbr,&cur_col);

				i=col_qua-cur_col+1;

			if (strlen(&text_str[cur_pos]) >= i)
			{
				ins_char[0]=text_str[cur_pos+i-1];

				cre_s_str_desc(ins_char);
				SMG$INSERT_CHARS(&disp_id,&s_str_desc,
							&line_nbr,&col_qua);
			}
			}
			}
			else
				ring_bell(1);
					break;

		case	SMG$K_TRM_CTRLR:
				refresh_screen();
					break;

		case	SMG$K_TRM_CR:
		case	VFM_KEY_ESC:
				SMG$SET_CURSOR_ABS(&curs_disp_id,
							&x_row,&x_col);
					return;

		default:
			if (((key_pr > 31) && (key_pr < 127)) ||
				((key_pr > 160) && (key_pr < 256)))
			{
				k=strlen(text_str);

			if (k+1 < buf_len)
			{
				for (j=k; j >= cur_pos; j--)
					text_str[j+1]=text_str[j];

				cur_pos++;

				text_str[cur_pos-1]=key_pr;
				ins_char[0]=key_pr;

				cre_s_str_desc(ins_char);

				if (cur_col < col_qua)
				{
					i=cur_col;
					cur_col++;
				}
				else
				{
					SMG$DELETE_CHARS(&disp_id,&1,
								&line_nbr,&1);
					i=col_qua-1;
				}

				SMG$INSERT_CHARS(&disp_id,&s_str_desc,
								&line_nbr,&i);
			}
			else
				ring_bell(1);
			}
		}
			SMG$SET_CURSOR_ABS(&disp_id,&line_nbr,&cur_col);
	}
	while (1 == 1);
	}
}

void accept_wild_spec(bgt_did_pp,wild_did_pp,title_str,wild_spec)
char	*title_str,		/* \0-terminated string */
	*wild_spec;		/* \0-terminated string */
int	*bgt_did_pp,
	*wild_did_pp;
{
	int	err_sw,
		parse_ret_st,
		mess_disp_id;

	char	sysmsg_text[1000];

	cre_paste_filew(bgt_did_pp,wild_did_pp,title_str);

	do
	{
		input_w_line(*wild_did_pp,1,wild_spec,800);
		fspec_remsp(wild_spec);

		if ((key_pr == VFM_KEY_ESC) ||
			((key_pr == SMG$K_TRM_CR) &&
			(strlen(wild_spec) == 0)))
						return;
		else
		{
			SMG$SET_CURSOR_ABS(wild_did_pp,&1,&1);
			cre_s_str_desc(wild_spec);
			SMG$PUT_LINE(wild_did_pp,&s_str_desc);
			color_file_line(*wild_did_pp,2);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			err_sw=0;

			parse_ret_st=parse_file_spec(wild_spec);

			if (parse_ret_st == SS$_NORMAL)
			{
				sys_file_scan(wild_spec);

			if ((fspec_item[0].name[0]+
				fspec_item[1].name[0]+
				fspec_item[2].name[0]+
				fspec_item[3].name[0]) == 0)
			{
				if (chk_substr_wocircum(wild_spec,"%")+
					chk_substr_wocircum(wild_spec,"?")+
					chk_substr_wocircum(wild_spec,"*"))
									return;
			}
			else
				err_sw=1;
			}
			else
				err_sw=1;


			if (err_sw)
				strcpy(sysmsg_text,vtfm_bgt[21]);
			else
				strcpy(sysmsg_text,vtfm_bgt[61]);

			disp_mess(&mess_disp_id,vtfm_bgt[8],
				sysmsg_text,(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,sysmsg_text)-1);

			SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

			SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		}
	}
	while (1 == 1);
}

void un_sel_files(dir_sw,sel_sw)
int	dir_sw,
	sel_sw;
{
	int	i,
		j=0,
		sel_ver,
		cur_ver,
		match_sw,
		bgt_disp_id,
		wild_disp_id,
		str_ret_st;

	char	sel_spec[800],
		file_spec[800],
		prev_fspec[800]={'\0'};

	struct	dsc$descriptor_s sel_s_str_desc;

	i=cur_dir_parms[dir_sw].dir_fqua;

	if (cur_dir_cont[dir_sw][0]->file_type >= 0) i++;

	if (((sel_sw == 1) &&
		(cur_dir_parms[dir_sw].sel_fqua < i)) ||
		((sel_sw == 0) && cur_dir_parms[dir_sw].sel_fqua))
	{
		strcpy(sel_spec,cur_dir_parms[dir_sw].sel_spec);

		if (sel_sw)
			accept_wild_spec(&bgt_disp_id,
				&wild_disp_id,vtfm_bgt[63],sel_spec);
		else
			accept_wild_spec(&bgt_disp_id,
				&wild_disp_id,vtfm_bgt[64],sel_spec);

		if (strlen(sel_spec) && (key_pr == SMG$K_TRM_CR))
	{
		strcpy(cur_dir_parms[dir_sw].sel_spec,sel_spec);

		sys_file_scan(sel_spec);

		if (fspec_item[5].name[0] == 0)
				strcpy(fspec_item[5].name,".");

		strcat(strcpy(sel_spec,
			fspec_item[4].name),fspec_item[5].name);

		if ((fspec_item[6].name[0] == 0) ||
			(strcmp(fspec_item[6].name,";") == 0))
					strcpy(fspec_item[6].name,";0");

		if (strchr(fspec_item[6].name,'*'))
					sel_ver=32768;
		else
			sel_ver=atoi(fspec_item[6].name+1);

		fspec_toupper(sel_spec);
		cre_s_str_desc(sel_spec);
		sel_s_str_desc=s_str_desc;

		for (i=0; i <= cur_dir_parms[dir_sw].dir_fqua; i++)
				if (cur_dir_cont[dir_sw][i]->file_type >= 0)
	{
		sys_file_scan(cur_dir_cont[dir_sw][i]->file_spec);

		strcat(strcpy(file_spec,
			fspec_item[4].name),fspec_item[5].name);

		cur_ver=atoi(fspec_item[6].name+1);

		fspec_toupper(file_spec);

		if (fspec_compare(prev_fspec,file_spec))
		{
			match_sw=0;

			strcpy(prev_fspec,file_spec);

			if (sel_ver <= 0) j=(-sel_ver)+1;

			cre_s_str_desc(file_spec);

			str_ret_st=
				STR$MATCH_WILD(&s_str_desc,&sel_s_str_desc);

			if (str_ret_st == STR$_MATCH) match_sw=1;
		}

		if (match_sw &&
			((sel_ver == 32768) ||
			((sel_ver > 0) && (cur_ver == sel_ver)) ||
			((sel_ver <= 0) && ((--j) == 0))))
		{
			if (sel_sw)
			{
				if (cur_dir_cont[dir_sw][i]->file_selp != '*')
				{
					cur_dir_cont[dir_sw][i]->file_selp='*';
					cur_dir_parms[dir_sw].sel_fqua++;
				}
			}
			else
			{
				if (cur_dir_cont[dir_sw][i]->file_selp == '*')
				{
					cur_dir_cont[dir_sw][i]->file_selp=' ';
					cur_dir_parms[dir_sw].sel_fqua--;
				}
			}
		}
	}
		SMG$DELETE_VIRTUAL_DISPLAY(&wild_disp_id);
		SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);

		file_bar_off(dir_sw);
		erase_dir_w(dir_sw);
		disp_dir_cont(dir_sw);
		file_bar_on(dir_sw);
	}
	else
	{
		SMG$DELETE_VIRTUAL_DISPLAY(&wild_disp_id);
		SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);
	}
	}
}

void find_files(dir_sw)
int	dir_sw;
{
	int	bgt_disp_id,
		wild_disp_id;

	char	find_spec[800];

	strcpy(find_spec,cur_dir_parms[dir_sw].find_spec);

	accept_wild_spec(&bgt_disp_id,
			&wild_disp_id,vtfm_bgt[65],find_spec);

	SMG$DELETE_VIRTUAL_DISPLAY(&wild_disp_id);
	SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);

	if (strlen(find_spec) && (key_pr == SMG$K_TRM_CR))
	{
		strcpy(cur_dir_parms[dir_sw].find_spec,find_spec);
		strcpy(find_spec,vtfm_bgt[49]);
		restore_dir_cont(dir_sw,find_spec,0);
	}
}

void cre_paste_filew(bgt_did_pp,file_did_pp,title_str)
char	*title_str;		/* \0-terminated string */
int	*bgt_did_pp,
	*file_did_pp;
{
	int	a_row=3,
		a_col=76;

	SMG$CREATE_VIRTUAL_DISPLAY(&a_row,&a_col,
			bgt_did_pp,&SMG$M_BORDER,&SMG$M_REVERSE);

	disp_w_label(*bgt_did_pp,title_str,SMG$K_TOP,
				str_centr_pos(78,title_str));

	a_row=1; a_col=74;

	SMG$CREATE_VIRTUAL_DISPLAY(&a_row,&a_col,
				file_did_pp,&NO_BORDER,&SMG$M_REVERSE);

	a_row=(term_row_qua-4)/2; a_col=(term_col_qua-76)/2+1;

	SMG$PASTE_VIRTUAL_DISPLAY(bgt_did_pp,&pstb_id,&a_row,&a_col);

	a_row++; a_col++;

	SMG$PASTE_VIRTUAL_DISPLAY(file_did_pp,&pstb_id,&a_row,&a_col);

	redraw_dialog(bgt_did_pp,file_did_pp);
	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
	if (has_color(C_POPUP))
	{
		color_popup(*bgt_did_pp,a_row-1,a_col-1,3,76);
		color_file_line(*file_did_pp,2);
	}
	else if (colors_enabled) SMG$FLUSH_BUFFER(&pstb_id);
}

int probe_dir_cont(dir_spec)
char	dir_spec[];		/* \0-terminated string */
{
	int	l,
		c_text=0,
		rms_ret_st;

	l=strlen(dir_spec);

	strcat(dir_spec,vtfm_bgt[47]);
	cre_s_str_desc(dir_spec);

	rms_ret_st=LIB$FIND_FILE(&s_str_desc,&d_str_desc,
					&c_text,0,0,0,&LIB$M_FIL_LONG_NAMES);

	LIB$FIND_FILE_END(&c_text);

	dir_spec[l]='\0';

	return rms_ret_st;
}

int delete_subdir_tree(bgt_did_pp,file_did_pp,subdir_spec)
char	subdir_spec[];		/* \0-terminated string */
int	*bgt_did_pp,
	*file_did_pp;
{
	int	i,
		sd_l,
		err_sw,
		c_text=0,
		stat_ret_st,
		rms_ret_st,
		sd_rms_ret_st,
		dsd_ret_st,
		cok_disp_id,
		mess_disp_id;

	char	sysmsg_text[1000],
		file_spec[4000],
		find_spec[4000],
		fspec[800];

	struct	dsc$descriptor_s all_s_str_desc;

	struct	FAB	src_fab;

#ifdef NAML
	struct	NAML	src_nam;
#endif

	sd_l=strlen(subdir_spec);

	strcat(strcpy(find_spec,subdir_spec),vtfm_bgt[47]);
	cre_s_str_desc(find_spec);
	all_s_str_desc=s_str_desc;

	i=0;

	do
	{
		dsd_ret_st=0;

		rms_ret_st=LIB$FIND_FILE(&all_s_str_desc,&d_str_desc,
					&c_text,0,0,0,&LIB$M_FIL_LONG_NAMES);

	switch (rms_ret_st)
	{
		case	RMS$_NORMAL:
				i++; err_sw=0;

			if (i == 1)
			{
			        SMG$SET_CURSOR_ABS(bgt_did_pp,&1,&1);

				cre_s_str_desc(subdir_spec);
				SMG$PUT_LINE(bgt_did_pp,&s_str_desc);
				color_file_line(*bgt_did_pp,1);

				SMG$ERASE_CHARS(file_did_pp,&74,&1,&1);
				color_file_line(*file_did_pp,2);
        			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}
				strncpy(file_spec,
					d_str_desc.dsc$a_pointer,
					d_str_desc.dsc$w_length);
				file_spec[d_str_desc.dsc$w_length]='\0';

				stat_ret_st=stat(file_spec,&file_info);

		if (stat_ret_st == 0)
		{
			if (file_info.st_mode & S_IFDIR)
			{
				strcpy(subdir_spec+sd_l-1,".");

				sys_file_scan(file_spec);

				strcat(strcat(subdir_spec,
						fspec_item[4].name),"]");

				dsd_ret_st=delete_subdir_tree(bgt_did_pp,
						file_did_pp,subdir_spec);

				strcpy(subdir_spec+sd_l-1,"]");

			if (dsd_ret_st != (-1))
			{
			        SMG$SET_CURSOR_ABS(bgt_did_pp,&1,&1);

				cre_s_str_desc(subdir_spec);
				SMG$PUT_LINE(bgt_did_pp,&s_str_desc);
				color_file_line(*bgt_did_pp,1);

				if ((dsd_ret_st) && (dsd_ret_st != RMS$_DNF))
				{
					sd_rms_ret_st=dsd_ret_st;
					err_sw=1;
				}
			}
                        }

				if ((err_sw == 0) && (dsd_ret_st != (-1)))
			{
				sys_file_scan(file_spec);

				strcat(strcat(strcpy(fspec,
						fspec_item[4].name),
						fspec_item[5].name),
						fspec_item[6].name);

				cre_s_str_desc(fspec);
				SMG$PUT_LINE(file_did_pp,&s_str_desc);
				color_file_line(*file_did_pp,2);

	                	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

				src_fab=cc$rms_fab;

			#ifdef NAML
				src_nam=cc$rms_naml;

				src_fab.fab$l_fna=(char *)(-1);
				src_fab.fab$b_fns=0;
				src_fab.fab$l_naml=&src_nam;
				src_nam.naml$l_long_filename=file_spec;
				src_nam.naml$l_long_filename_size=
							strlen(file_spec);
			#else
				src_fab.fab$l_fna=file_spec;
				src_fab.fab$b_fns=strlen(file_spec);
			#endif

				src_fab.fab$w_ifi=0;

				sd_rms_ret_st=SYS$ERASE(&src_fab);

				if (sd_rms_ret_st != RMS$_NORMAL)
				{
					err_sw=(-2);

					if (sd_rms_ret_st == RMS$_MKD)
						sd_rms_ret_st=
							src_fab.fab$l_stv;
				}
			}
		}
		else
		{
			err_sw=1;

			if (stat_ret_st == (-2))
					sd_rms_ret_st=RMS$_PRV;
			else
				sd_rms_ret_st=vaxc$errno;
		}

		if (dsd_ret_st != (-1))
		{
			dsd_ret_st=0;

			if (err_sw == 1)
		{
			sys_file_scan(file_spec);

			strcat(strcat(strcpy(fspec,
					fspec_item[4].name),
					fspec_item[5].name),
					fspec_item[6].name);

			cre_s_str_desc(fspec);
			SMG$PUT_LINE(file_did_pp,&s_str_desc);
			color_file_line(*file_did_pp,2);

                	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		}

		if (err_sw)
		{
			get_sysmsg(sd_rms_ret_st,sysmsg_text);

			disp_mess(&mess_disp_id,
				vtfm_bgt[8],sysmsg_text,
				(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,sysmsg_text)-1);

			SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

			SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			cok_handler(&cok_disp_id,"",
				vtfm_bgt[75],(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,vtfm_bgt[75])-1,1);

			SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);

			if (key_pr != SMG$K_TRM_CR) dsd_ret_st=(-1);
		}
		}
				break;
		case	RMS$_FNF:
		case	RMS$_NMF:
				break;
		default:
				dsd_ret_st=rms_ret_st;
	}
	}
	while ((dsd_ret_st == 0) &&
		(rms_ret_st != RMS$_FNF) && (rms_ret_st != RMS$_NMF));

	LIB$FIND_FILE_END(&c_text);

	return dsd_ret_st;
}

void delete_files(dir_sw)
int	dir_sw;
{
	int	i,
		sel_fqua,
		del_fqua=0,
		err_sw,
		stat_ret_st,
		rms_ret_st,
		dsd_ret_st,
		cok_disp_id,
		bgt_disp_id,
		file_disp_id,
		mess_disp_id;

	char	sysmsg_text[1000],
		file_spec[800],
		subdir_spec[3200];

	struct	FAB	src_fab;

#ifdef NAML
	struct	NAML	src_nam;
#endif

	i=cur_dir_parms[dir_sw].dir_cpos;

	if (cur_dir_parms[dir_sw].sel_fqua)
	{
		sprintf(sysmsg_text,"%u %s",
			cur_dir_parms[dir_sw].sel_fqua,vtfm_bgt[23]);

		if (cur_dir_parms[dir_sw].sel_fqua > 1)
					strcat(sysmsg_text,"s");

		strcat(sysmsg_text,vtfm_bgt[66]);
	}
	else
		if (cur_dir_cont[dir_sw][i]->file_type >= 0)
			sprintf(sysmsg_text,"%s%s",vtfm_bgt[67],vtfm_bgt[66]);
	else
	{
		ring_bell(1);
		return;
	}

	cok_handler(&cok_disp_id,vtfm_bgt[56],sysmsg_text,
					(term_row_qua-6)/2,
					str_centr_pos(term_col_qua,
					sysmsg_text)-1,0);

	if (key_pr == SMG$K_TRM_CR)
	{
		if (cur_dir_parms[dir_sw].sel_fqua == 0)
			cur_dir_cont[dir_sw][i]->file_selp='*';

		sel_fqua=cur_dir_parms[dir_sw].sel_fqua;

		i=(-1);

		do
			i++;

		while (cur_dir_cont[dir_sw][i]->file_selp != '*');

		SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);

		cre_paste_filew(&bgt_disp_id,&file_disp_id,vtfm_bgt[22]);

		do
		{
			dsd_ret_st=0;

			if (cur_dir_cont[dir_sw][i]->file_selp == '*')
		{
			sel_fqua--; err_sw=0;

			strcpy(file_spec,cur_dir_cont[dir_sw][i]->file_spec);

			stat_ret_st=stat(file_spec,&file_info);

		if (stat_ret_st == 0)
		{
			if (file_info.st_mode & S_IFDIR)
			{
				sys_file_scan(file_spec);

				strcat(strcat(strcpy(subdir_spec,
					"[."),fspec_item[4].name),"]");

				dsd_ret_st=delete_subdir_tree(&bgt_disp_id,
						&file_disp_id,subdir_spec);

			if (dsd_ret_st != (-1))
			{
				SMG$ERASE_CHARS(&bgt_disp_id,&76,&1,&1);
				color_file_line(bgt_disp_id,1);
			        SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

				if ((dsd_ret_st) && (dsd_ret_st != RMS$_DNF))
				{
					rms_ret_st=dsd_ret_st;
					err_sw=1;
				}
			}
			}

			if ((err_sw == 0) && (dsd_ret_st != (-1)))
		{
			cre_s_str_desc(file_spec);
			SMG$PUT_LINE(&file_disp_id,&s_str_desc);
			color_file_line(file_disp_id,2);

                	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

				src_fab=cc$rms_fab;

			#ifdef NAML
				src_nam=cc$rms_naml;

				src_fab.fab$l_fna=(char *)(-1);
				src_fab.fab$b_fns=0;
				src_fab.fab$l_naml=&src_nam;
				src_nam.naml$l_long_filename=file_spec;
				src_nam.naml$l_long_filename_size=
							strlen(file_spec);
			#else
				src_fab.fab$l_fna=file_spec;
				src_fab.fab$b_fns=strlen(file_spec);
			#endif

				src_fab.fab$w_ifi=0;

				rms_ret_st=SYS$ERASE(&src_fab);

				if (rms_ret_st != RMS$_NORMAL)
				{
					err_sw=(-2);

					if (rms_ret_st == RMS$_MKD)
						rms_ret_st=
							src_fab.fab$l_stv;
				}
		}
		}
		else
		{
			err_sw=1;

			if (stat_ret_st == (-2))
					rms_ret_st=RMS$_PRV;
			else
				rms_ret_st=vaxc$errno;
		}

		if (dsd_ret_st != (-1))
		{
			dsd_ret_st=0;

			if (err_sw == 1)
		{
			cre_s_str_desc(file_spec);
			SMG$PUT_LINE(&file_disp_id,&s_str_desc);
			color_file_line(file_disp_id,2);

                	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		}

		if (err_sw)
		{
			if (cur_dir_parms[dir_sw].sel_fqua == 0)
				cur_dir_cont[dir_sw][i]->file_selp=' ';

				get_sysmsg(rms_ret_st,sysmsg_text);

				disp_mess(&mess_disp_id,
					vtfm_bgt[8],sysmsg_text,
					(term_row_qua-4)/2+3,
					str_centr_pos(term_col_qua,
							sysmsg_text)-1);

				SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

				SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

				SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			if (sel_fqua > 0)
			{
				cok_handler(&cok_disp_id,"",
					vtfm_bgt[75],(term_row_qua-4)/2+3,
					str_centr_pos(term_col_qua,
							vtfm_bgt[75])-1,1);

				SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);

				if (key_pr != SMG$K_TRM_CR) sel_fqua=0;
			}
		}
		else
		{
			cur_dir_cont[dir_sw][i]->file_selp=' ';
			del_fqua++;

			if (cur_dir_parms[dir_sw].sel_fqua)
				cur_dir_parms[dir_sw].sel_fqua--;
		}
		}
		else
			if (cur_dir_parms[dir_sw].sel_fqua == 0)
				cur_dir_cont[dir_sw][i]->file_selp=' ';
		}
			i++;
		}
		while ((dsd_ret_st == 0) && (sel_fqua > 0));

		SMG$DELETE_VIRTUAL_DISPLAY(&file_disp_id);
		SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);

		if (del_fqua)
			restore_dir_cont(dir_sw,"",1);
	}
	else
		SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);
}

int chk_substr_wocircum(src_str,sub_str)
char	*src_str,		/* \0-terminated string */
	*sub_str;		/* \0-terminated string */
{
	char	*src_p,
		*sub_p;

	src_p=src_str;

	do
	{
		sub_p=strstr(src_p,sub_str);

		if (sub_p)
		{
			if (sub_p != src_str)
			{
				sub_p--;

				if (*sub_p == '^')
				{
					sub_p++;
					src_p=sub_p+1;
				}
				else
					return 1;
			}
			else
				return 1;
		}
	}
	while (sub_p);

	return 0;
}

int scan_file_spec(dir_sw,file_spec,f_name,f_ext,f_ver,dfs_sw)
char	*file_spec,		/* \0-terminated string */
	*f_name,		/* \0-terminated string */
	*f_ext,			/* \0-terminated string */
	*f_ver;			/* \0-terminated string */
int	dir_sw,
	dfs_sw;
{
	int	i,
		l,
		err_sw,
		parse_ret_st,
		sys_ret_st,
		rms_ret_st,
		mess_disp_id;

	char	sysmsg_text[1000],
		x_file_spec[4000],
		y_file_spec[4000],
		*brack_p;

	struct	fspec_item_name	x_fspec_item[7];

	strcpy(x_file_spec,file_spec);

	err_sw=0;

	parse_ret_st=parse_file_spec(x_file_spec);

	if (parse_ret_st == SS$_NORMAL)
	{
		sys_file_scan(x_file_spec);

		if (fspec_item[3].name[0])
		{
			strcpy(x_file_spec,fspec_item[3].name);

			chg_dir_brack_comma(x_file_spec);

			strcpy(fspec_item[3].name,x_file_spec);
		}

		strcpy(x_file_spec,"");

		for (i=3; i<=6; i++)
			strcat(x_file_spec,fspec_item[i].name);

	if (((fspec_item[0].name[0]+
		fspec_item[2].name[0]) == 0) &&
		(chk_substr_wocircum(x_file_spec,"%") == 0) &&
		(chk_substr_wocircum(x_file_spec,"?") == 0) &&
		(strchr(fspec_item[3].name,'*') == NULL) &&
		(chk_substr_wocircum(fspec_item[3].name,"..") == 0) &&
		(chk_substr_wocircum(fspec_item[3].name,".-") == 0) &&
		(chk_substr_wocircum(fspec_item[3].name,"[.") == 0) &&
		(chk_substr_wocircum(fspec_item[3].name,"[-") == 0))
	{
		for (i=4; i<=6; i++)
		{
			l=strlen(fspec_item[i].name);

			if ((strchr(fspec_item[i].name,'*')) &&
				(strspn(fspec_item[i].name,".*;") < l))
								err_sw=1;

			if ((i == 6) && (err_sw == 0) &&
				(fspec_item[6].name[0]) &&
				(strchr(fspec_item[6].name,'*') == NULL))
			{
				l=atoi(fspec_item[6].name+1);
				if (abs(l) > 32767) err_sw=1;
			}
		}

		if ((err_sw == 0) && (dfs_sw == 0) &&
			(((fspec_item[1].name[0]+
			fspec_item[3].name[0]) &&
			(fspec_item[4].name[0]+
			fspec_item[5].name[0]+
			fspec_item[6].name[0])) ||
			(((fspec_item[1].name[0]+
			fspec_item[3].name[0]) == 0) &&
			(fspec_item[5].name[0]+
			fspec_item[6].name[0])))) err_sw=1;

		strcpy(x_file_spec,"");

		if ((err_sw == 0) &&
			(fspec_item[3].name[0] == 0) &&
			(fspec_item[1].name[0] ||
			((fspec_item[1].name[0]+
			fspec_item[5].name[0]+
			fspec_item[6].name[0]) == 0)))
		{
			if (fspec_item[1].name[0])
			{
				strcpy(x_file_spec,fspec_item[1].name);
				l=strlen(x_file_spec);
				x_file_spec[l-1]='\0';
			}
			else
				strcpy(x_file_spec,fspec_item[4].name);

			sys_ret_st=translate_dirlnm(x_file_spec);

			if (sys_ret_st == SS$_NORMAL)
			{
				for (i=0; i<=6; i++)
					x_fspec_item[i]=fspec_item[i];

				sys_file_scan(x_file_spec);

				strcpy(x_file_spec,"");

				for (i=2; i<=6; i++)
					strcat(x_file_spec,fspec_item[i].name);

		if (fspec_item[0].name[0] ||
			chk_substr_wocircum(x_file_spec,"%") ||
			chk_substr_wocircum(x_file_spec,"?") ||
			strchr(fspec_item[2].name,'*') ||
			chk_substr_wocircum(fspec_item[2].name,"..") ||
			chk_substr_wocircum(fspec_item[2].name,".-") ||
			chk_substr_wocircum(fspec_item[2].name,"[-") ||
			strchr(fspec_item[3].name,'*') ||
			chk_substr_wocircum(fspec_item[3].name,"..") ||
			chk_substr_wocircum(fspec_item[3].name,".-") ||
			chk_substr_wocircum(fspec_item[3].name,"[-")) err_sw=1;

			if (err_sw == 0)
			{
				strcpy(x_file_spec,"");

				for (i=0; i<=6; i++)
				{
					strcat(x_file_spec,fspec_item[i].name);
					fspec_item[i]=x_fspec_item[i];
				}
			}
			}
		}
	}
	else
		err_sw=1;
	}
	else
		err_sw=1;

	if (err_sw)
	{
		if (dfs_sw)
			disp_mess(&mess_disp_id,
				vtfm_bgt[8],vtfm_bgt[21],
				(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,vtfm_bgt[21])-1);
		else
			disp_mess(&mess_disp_id,
				vtfm_bgt[8],vtfm_bgt[11],
				(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,vtfm_bgt[11])-1);

		SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

		SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

		SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
	}
	else
	{
		if ((fspec_item[3].name[0] == 0) &&
			(fspec_item[1].name[0] ||
			((fspec_item[1].name[0]+
			fspec_item[5].name[0]+
			fspec_item[6].name[0]) == 0)))
		{
			if (fspec_item[1].name[0])
		{
			if (sys_ret_st == SS$_NORMAL)
			{
				if (strchr(x_file_spec,':'))
				{
					strcpy(y_file_spec,fspec_item[1].name);
					strcpy(fspec_item[1].name,x_file_spec);
					strcpy(x_file_spec,y_file_spec);
				}
				else
				{
					strcpy(fspec_item[3].name,x_file_spec);
					strcpy(fspec_item[1].name,"");
				}
			}
		}
		else
		{
			if (sys_ret_st == SS$_NORMAL)
			{
				if (strchr(x_file_spec,':'))
				{
					strcpy(fspec_item[1].name,x_file_spec);
					strcat(strcpy(x_file_spec,
						fspec_item[4].name),":");
				}
				else
					strcpy(fspec_item[3].name,x_file_spec);

				strcpy(fspec_item[4].name,"");
			}
			else
				if (dfs_sw == 0)
				{
					err_sw=1;
					rms_ret_st=RMS$_DIR;
				}
		}
		}

		if (err_sw == 0)
		{

			if (fspec_item[1].name[0] == 0)
			{
				brack_p=strchr(cur_dir_parms[dir_sw].dir_spec,
									'[');
				*brack_p='\0';
				strcpy(fspec_item[1].name,
					cur_dir_parms[dir_sw].dir_spec);
				*brack_p='[';
			}

			sys_ret_st=get_phys_disk_name(fspec_item[1].name,
								y_file_spec);

			if (sys_ret_st != SS$_NORMAL)
			{
				err_sw=1;
				rms_ret_st=sys_ret_st;
			}

		if (err_sw == 0)
		{
			strcpy(y_file_spec,fspec_item[1].name);
			strcat(y_file_spec,fspec_item[3].name);

			rms_ret_st=probe_dir_cont(y_file_spec);

			if ((rms_ret_st != RMS$_NORMAL) &&
				(rms_ret_st != RMS$_FNF) &&
					(rms_ret_st != RMS$_PRV)) err_sw=1;
			else
			{
				brack_p=strchr(fspec_item[1].name,'[');

			if (brack_p)
			{
				for (i=0; i<=6; i++)
					x_fspec_item[i]=fspec_item[i];

				strcpy(y_file_spec,fspec_item[1].name);

				sys_file_scan(y_file_spec);

				if (fspec_item[3].name[0] == 0)
					strcpy(x_fspec_item[1].name,
								x_file_spec);
				else
				{
					x_fspec_item[1]=fspec_item[1];
					strcpy(x_fspec_item[3].name,
							fspec_item[2].name);
					strcat(x_fspec_item[3].name,
							fspec_item[3].name);
				}

				for (i=0; i<=6; i++)
					fspec_item[i]=x_fspec_item[i];
			}

				str_toupper(fspec_item[1].name);

			if (strcmp(fspec_item[1].name,
						"SYS$DISK:") == 0)
			{
				fspec_item[1].name[8]='\0';

				sys_ret_st=
					translate_lnm(fspec_item[1].name);

				if (sys_ret_st != SS$_NORMAL)
				{
					err_sw=1;
					rms_ret_st=RMS$_LNE;
				}
			}

			if (err_sw == 0)
			{
				brack_p=strchr(cur_dir_parms[dir_sw].dir_spec,
									'[');

				if ((fspec_item[3].name[0] == 0) ||
					(strcmp(fspec_item[3].name,"[]") == 0))
						strcpy(fspec_item[3].name,
								brack_p);

				for (i=0; i<=6; i++)
					x_fspec_item[i]=fspec_item[i];

				strcpy(x_file_spec,fspec_item[3].name);

				sys_file_scan(x_file_spec);

				if (fspec_item[3].name[0] == 0)
						strcpy(fspec_item[3].name,
								brack_p);

				if (fspec_item[3].name[1] == '.')
				{
					strcpy(x_file_spec,brack_p);
					l=strlen(x_file_spec);
					brack_p=x_file_spec+l-1;
					strcpy(brack_p,fspec_item[3].name+1);
					strcpy(fspec_item[3].name,x_file_spec);
				}

				if (fspec_item[2].name[0])
				{
					strcpy(x_file_spec,fspec_item[2].name);
					l=strlen(x_file_spec);
					brack_p=x_file_spec+l-1;
					strcpy(brack_p,fspec_item[3].name+1);
					strcpy(fspec_item[3].name,x_file_spec);
				}

					x_fspec_item[3]=fspec_item[3];

					for (i=0; i<=6; i++)
						fspec_item[i]=x_fspec_item[i];
			}
			}
		}
		}

		if (err_sw)
		{
			get_sysmsg(rms_ret_st,sysmsg_text);

			disp_mess(&mess_disp_id,
				vtfm_bgt[8],sysmsg_text,
				(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,sysmsg_text)-1);

			SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

			SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		}
	}

	if (err_sw == 0)
	{
		strcpy(file_spec,fspec_item[1].name);
		strcat(file_spec,fspec_item[3].name);

		if (dfs_sw)
		{
			strcpy(f_name,fspec_item[4].name);
			strcpy(f_ext,fspec_item[5].name);
			strcpy(f_ver,fspec_item[6].name);

			if (f_name[0] == 0) strcpy(f_name,"*");
			if (f_ext[0]  == 0) strcpy(f_ext,".*");
			if (f_ver[0]  == 0) strcpy(f_ver,";*");
		}
	}

	return err_sw;
}

int translate_lnm(log_name)
char	*log_name;			/* \0-terminated string */
					/* Logical name on input */
{					/* Eqv string on output  */
	int	sys_ret_st;

	char	eqv_lnm[4000];

	$DESCRIPTOR(lnmtbl_desc,"LNM$PROCESS_TABLE");

	eqvlnm_item.eqvlnm_buff_len=sizeof(eqv_lnm);
	eqvlnm_item.item_code=LNM$_STRING;
	eqvlnm_item.eqvlnm_buff_addr=eqv_lnm;
	eqvlnm_item.eqvlnm_len_addr=&eqv_lnm_len;
	eqvlnm_item.term=0;

	cre_s_str_desc(log_name);

	sys_ret_st=SYS$TRNLNM(&LNM$M_CASE_BLIND,
				&lnmtbl_desc,&s_str_desc,0,&eqvlnm_item);

	if (sys_ret_st == SS$_NORMAL)
	{
		eqv_lnm[eqv_lnm_len]='\0';
		strcpy(log_name,eqv_lnm);
	}

	return sys_ret_st;
}

int translate_dirlnm(dir_spec)
char	*dir_spec;			/* \0-terminated string */
					/* Dir logical name on input   */
{					/* Dir specification on output */
	int	i,
		parse_ret_st,
		sys_ret_st;

	char	eqv_dirlnm[4000],
		x_eqv_dirlnm[4000];

	struct	fspec_item_name	x_fspec_item[7];

	$DESCRIPTOR(lnmtbl_desc,"LNM$FILE_DEV");

	eqvlnm_item.eqvlnm_buff_len=sizeof(eqv_dirlnm);
	eqvlnm_item.item_code=LNM$_STRING;
	eqvlnm_item.eqvlnm_buff_addr=eqv_dirlnm;
	eqvlnm_item.eqvlnm_len_addr=&eqv_lnm_len;
	eqvlnm_item.term=0;

	strcpy(eqv_dirlnm,dir_spec);

	do
	{
		strcpy(x_eqv_dirlnm,eqv_dirlnm);
		cre_s_str_desc(x_eqv_dirlnm);

		sys_ret_st=SYS$TRNLNM(&LNM$M_CASE_BLIND,
				&lnmtbl_desc,&s_str_desc,0,&eqvlnm_item);

		if (sys_ret_st == SS$_NORMAL)
				eqv_dirlnm[eqv_lnm_len]='\0';
	}
	while ((sys_ret_st == SS$_NORMAL) && 
			(eqv_dirlnm[eqv_lnm_len-1] != ':') &&
			(eqv_dirlnm[eqv_lnm_len-1] != ']') &&
			(eqv_dirlnm[eqv_lnm_len-1] != '>'));

	if (sys_ret_st == SS$_NORMAL)
	{
		parse_ret_st=parse_file_spec(eqv_dirlnm);

		if (parse_ret_st == SS$_NORMAL)
		{
			for (i=0; i<=6; i++)
				x_fspec_item[i]=fspec_item[i];

			sys_file_scan(eqv_dirlnm);

			if ((fspec_item[4].name[0]+
				fspec_item[5].name[0]+
				fspec_item[6].name[0]) == 0)
			{
				strcpy(dir_spec,eqv_dirlnm);
				chg_dir_brack_comma(dir_spec);
			}
			else
				sys_ret_st=SS$_NOLOGNAM;

			for (i=0; i<=6; i++)
				fspec_item[i]=x_fspec_item[i];
		}
		else
			sys_ret_st=SS$_NOLOGNAM;
	}

	return sys_ret_st;
}

/* F2 prompts for a directory. Ctrl+L and Ctrl+_ supply it directly. */
void goto_dir(dir_sw,preset)
int	dir_sw;
const char *preset;
{
	int bgt_disp_id,dir_disp_id;
	char dir_spec[4000],dir_spec_w[4000];
	struct tag_dir_parms *panel=&cur_dir_parms[dir_sw];

	if (preset)
		strcpy(dir_spec_w,preset);
	else
	{
		dir_spec_w[0]='\0';
		cre_paste_filew(&bgt_disp_id,&dir_disp_id,vtfm_bgt[62]);
	}

	for (;;)
	{
		if (!preset)
		{
			input_w_line(dir_disp_id,1,dir_spec_w,4000);
			/* Discard all dialog time, including earlier rejected attempts. */
			PERF(perf_begin("F2"));
			fspec_remsp(dir_spec_w);
			if (key_pr==VFM_KEY_ESC ||
			    (key_pr==SMG$K_TRM_CR && !dir_spec_w[0]))
			{
				PERF(perf_begin("F2Cancel"));
				SMG$DELETE_VIRTUAL_DISPLAY(&dir_disp_id);
				SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);
				return;
			}
			SMG$SET_CURSOR_ABS(&dir_disp_id,&1,&1);
			cre_s_str_desc(dir_spec_w);
			SMG$PUT_LINE(&dir_disp_id,&s_str_desc);
			color_file_line(dir_disp_id,2);
			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		}

		strcpy(dir_spec,dir_spec_w);
		if (!scan_file_spec(dir_sw,dir_spec,NULL,NULL,NULL,0))
		{
			if (strlen(dir_spec)<sizeof panel->dir_spec &&
			    strchr(dir_spec,'[')) break;
			ring_bell(1);
		}
		/* A failed lookup may have waited for an acknowledgement. */
		PERF(perf_start=0);
		if (preset) return;
	}

	if (!preset)
	{
		SMG$DELETE_VIRTUAL_DISPLAY(&dir_disp_id);
		SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);
	}

	strcpy(panel->dir_spec,dir_spec);
	if (dir_sw==oper_dir) set_def_dir(panel->dir_spec);
	strcpy(panel->find_spec,vtfm_bgt[47]);
	strcpy(dir_spec,vtfm_bgt[49]);
	restore_dir_cont(dir_sw,dir_spec,0);
}

int get_max_fver(file_spec)
char	*file_spec;		/* \0-terminated string */
{
	int	i,
		c_text=0,
		rms_ret_st,
		max_fver;

	char	in_fspec[4000],
		ou_fspec[4000];

	struct	fspec_item_name	x_fspec_item[7];

	for (i=0; i<=6; i++)
		x_fspec_item[i]=fspec_item[i];

	strcpy(in_fspec,file_spec);

	sys_file_scan(in_fspec);

	strcat(strcat(strcpy(in_fspec,
		fspec_item[4].name),fspec_item[5].name),";*");

	cre_s_str_desc(in_fspec);

	rms_ret_st=LIB$FIND_FILE(&s_str_desc,&d_str_desc,
					&c_text,0,0,0,&LIB$M_FIL_LONG_NAMES);

	LIB$FIND_FILE_END(&c_text);

	if (rms_ret_st == RMS$_NORMAL)
	{
		strncpy(ou_fspec,d_str_desc.dsc$a_pointer,
					d_str_desc.dsc$w_length);
		ou_fspec[d_str_desc.dsc$w_length]='\0';

		sys_file_scan(ou_fspec);

		max_fver=atoi(fspec_item[6].name+1);
	}
	else
		max_fver=0;

	for (i=0; i<=6; i++)
		fspec_item[i]=x_fspec_item[i];

	return max_fver;
}

void edit_file(dir_sw)
int	dir_sw;
{
	int	i,
		err_sw,
		rec_sw,
		parse_ret_st,
		rms_ret_st,
		sys_ret_st,
		bgt_disp_id,
		file_disp_id,
		save_disp_id,
		mess_disp_id,
		cok_disp_id,
		bef_edit_max_fver,
		aft_edit_max_fver;

	char	file_spec[800]={'\0'},
		jou_spec[4000];

	i=cur_dir_parms[dir_sw].dir_cpos;

	if (cur_dir_cont[dir_sw][i]->file_type == 1)
		strcpy(file_spec,cur_dir_cont[dir_sw][i]->file_spec);

	cre_paste_filew(&bgt_disp_id,&file_disp_id,vtfm_bgt[74]);

	do
	{
		input_w_line(file_disp_id,1,file_spec,800);
		fspec_remsp(file_spec);

		if ((key_pr == VFM_KEY_ESC) ||
			((key_pr == SMG$K_TRM_CR) &&
				(strlen(file_spec) == 0)))
		{
			SMG$DELETE_VIRTUAL_DISPLAY(&file_disp_id);
			SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);
					return;
		}
		else
		{
			SMG$SET_CURSOR_ABS(&file_disp_id,&1,&1);
			cre_s_str_desc(file_spec);
			SMG$PUT_LINE(&file_disp_id,&s_str_desc);
			color_file_line(file_disp_id,2);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			err_sw=0;

			parse_ret_st=parse_file_spec(file_spec);

			if (parse_ret_st == SS$_NORMAL)
			{
				sys_file_scan(file_spec);

			if (((fspec_item[0].name[0]+
				fspec_item[1].name[0]+
				fspec_item[2].name[0]+
				fspec_item[3].name[0]) == 0) &&
				((chk_substr_wocircum(file_spec,"%")+
				chk_substr_wocircum(file_spec,"?")+
				chk_substr_wocircum(file_spec,"*")) == 0))
			{
				if (fspec_item[6].name[0])
				{
					i=atoi(fspec_item[6].name+1);
					if (abs(i) > 32767) err_sw=1;
				}
			}
			else
				err_sw=1;
			}
			else
				err_sw=1;


			if (err_sw)
			{
				disp_mess(&mess_disp_id,
					vtfm_bgt[8],vtfm_bgt[21],
					(term_row_qua-4)/2+3,
					str_centr_pos(term_col_qua,
							vtfm_bgt[21])-1);

				SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

				SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

				SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}
			else
			{
				rec_sw=0;
				if (!editor.external[0])
				{
					if (fspec_item[5].name[0] == 0)
						strcpy(fspec_item[5].name,".");

					if (fspec_item[6].name[0] == 0)
						strcpy(fspec_item[6].name,";");

					strcpy(file_spec,"");

					for (i=4; i<=6; i++)
						strcat(file_spec,fspec_item[i].name);

					strcpy(jou_spec,vtfm_bgt[70]);

					sys_ret_st=translate_lnm(jou_spec);

					if (sys_ret_st == SS$_NORMAL)
					{
						parse_ret_st=parse_file_spec(jou_spec);

						if (parse_ret_st == SS$_NORMAL)
					{
						sys_file_scan(jou_spec);

						if (((fspec_item[0].name[0]+
							fspec_item[4].name[0]+
							fspec_item[5].name[0]+
							fspec_item[6].name[0]) == 0) &&
							(fspec_item[1].name[0]+
							fspec_item[2].name[0]+
							fspec_item[3].name[0]))
						strcat(strcpy(jou_spec,
							fspec_item[1].name),
								fspec_item[3].name);
						else
							strcpy(jou_spec,vtfm_bgt[71]);
					}
					else
						strcpy(jou_spec,vtfm_bgt[71]);
					}
					else
						strcpy(jou_spec,vtfm_bgt[71]);

					i=strlen(jou_spec);

					if ((jou_spec[i-1] != ':') &&
						(jou_spec[i-1] != ']'))
							strcat(jou_spec,":");

					sys_file_scan(file_spec);

					strcat(strcat(fspec_item[4].name,"_"),
								fspec_item[5].name+1);

					strcat(strncat(jou_spec,
						fspec_item[4].name,39),vtfm_bgt[72]);

					rms_ret_st=probe_file_exist(jou_spec);

					if (rms_ret_st == RMS$_NORMAL) rec_sw=1;

					if (rec_sw)
					{
						cok_handler(&cok_disp_id,"",
							vtfm_bgt[76],(term_row_qua-4)/2+3,
							str_centr_pos(term_col_qua,
									vtfm_bgt[76])-1,1);

						SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);

						if (key_pr != SMG$K_TRM_CR) rec_sw=0;
					}
				}

			if (key_pr != VFM_KEY_ESC)
			{
				SMG$DELETE_VIRTUAL_DISPLAY(&file_disp_id);
				SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);

				bef_edit_max_fver=get_max_fver(file_spec);

				SMG$ERASE_PASTEBOARD(&pstb_id);

				SMG$SAVE_PHYSICAL_SCREEN(&pstb_id,
							&save_disp_id);
				set_term_pasthru(0);

				CURSOR_TO_HOME;

				printf("%s%s\n",vtfm_bgt[34],"...");

				invoke_file_tool(&editor,file_spec,rec_sw);
				set_term_row_col();

				SMG$RESTORE_PHYSICAL_SCREEN(&pstb_id,
							&save_disp_id);

				SMG$DELETE_VIRTUAL_DISPLAY(&save_disp_id);

				aft_edit_max_fver=get_max_fver(file_spec);

				sys_file_scan(file_spec);

				strcpy(fspec_item[6].name,";32768");
				strcpy(file_spec,"");

				for (i=4; i<=6; i++)
					strcat(file_spec,fspec_item[i].name);

				if (aft_edit_max_fver != bef_edit_max_fver)
				{
					strcpy(cur_dir_parms[dir_sw].find_spec,
							vtfm_bgt[47]);
					restore_dir_cont(dir_sw,file_spec,1);
				}
				else
					restore_dir_cont(dir_sw,"",1);

				return;
			}
			}
		}
	}
	while (1 == 1);
}

void view_file(dir_sw)
int	dir_sw;
{
	int	i,
		save_disp_id,
		bef_edit_max_fver,
		aft_edit_max_fver;

	char	file_spec[800];

	i=cur_dir_parms[dir_sw].dir_cpos;

	if (cur_dir_cont[dir_sw][i]->file_type == 1)
	{
		strcpy(file_spec,cur_dir_cont[dir_sw][i]->file_spec);

		bef_edit_max_fver=get_max_fver(file_spec);

		SMG$ERASE_PASTEBOARD(&pstb_id);

		SMG$SAVE_PHYSICAL_SCREEN(&pstb_id,&save_disp_id);

		set_term_pasthru(0);

		CURSOR_TO_HOME;

		printf("%s%s\n",vtfm_bgt[32],"...");

		invoke_file_tool(&viewer,file_spec,0);
		set_term_row_col();

		SMG$RESTORE_PHYSICAL_SCREEN(&pstb_id,&save_disp_id);

		SMG$DELETE_VIRTUAL_DISPLAY(&save_disp_id);

		aft_edit_max_fver=get_max_fver(file_spec);

		sys_file_scan(file_spec);

		strcpy(fspec_item[6].name,";32768");
		strcpy(file_spec,"");

		for (i=4; i<=6; i++)
			strcat(file_spec,fspec_item[i].name);

		if (aft_edit_max_fver != bef_edit_max_fver)
		{
			strcpy(cur_dir_parms[dir_sw].find_spec,vtfm_bgt[47]);
			restore_dir_cont(dir_sw,file_spec,1);
		}
		else
			restore_dir_cont(dir_sw,"",1);
	}
	else
		ring_bell(1);
}

int probe_file_exist(file_spec)
char	*file_spec;		/* \0-terminated string */
{
	int	c_text=0,
		rms_ret_st;

	cre_s_str_desc(file_spec);

	rms_ret_st=LIB$FIND_FILE(&s_str_desc,&d_str_desc,
					&c_text,0,0,0,&LIB$M_FIL_LONG_NAMES);

	LIB$FIND_FILE_END(&c_text);

	return rms_ret_st;
}

void make_dir(dir_sw)
int	dir_sw;
{
	int	err_sw,
		rms_ret_st,
		parse_ret_st,
		stat_ret_st,
		bgt_disp_id,
		dir_disp_id,
		mess_disp_id;

	char	dir_name_w[800]={'\0'},
		sysmsg_text[1000],
		dir_spec[800];

	struct	stat file_info;

	cre_paste_filew(&bgt_disp_id,&dir_disp_id,vtfm_bgt[77]);

	do
	{
		input_w_line(dir_disp_id,1,dir_name_w,800);
		fspec_remsp(dir_name_w);

		if ((key_pr == VFM_KEY_ESC) ||
			((key_pr == SMG$K_TRM_CR) &&
				(strlen(dir_name_w) == 0)))
		{
			SMG$DELETE_VIRTUAL_DISPLAY(&dir_disp_id);
			SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);
					return;
		}
		else
		{
			err_sw=0;		

			SMG$SET_CURSOR_ABS(&dir_disp_id,&1,&1);
			cre_s_str_desc(dir_name_w);
			SMG$PUT_LINE(&dir_disp_id,&s_str_desc);
			color_file_line(dir_disp_id,2);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			parse_ret_st=parse_file_spec(dir_name_w);

			if (parse_ret_st == SS$_NORMAL)
			{
				sys_file_scan(dir_name_w);

			if (((fspec_item[0].name[0]+
				fspec_item[1].name[0]+
				fspec_item[2].name[0]+
				fspec_item[3].name[0]+
				fspec_item[5].name[0]+
				fspec_item[6].name[0]) == 0) &&
				((chk_substr_wocircum(dir_name_w,"%")+
				chk_substr_wocircum(dir_name_w,"?")+
				chk_substr_wocircum(dir_name_w,"*")) == 0))
			{
				strcpy(dir_spec,dir_name_w);
				strcat(dir_spec,vtfm_bgt[26]);
				strcat(dir_spec,";1");

				rms_ret_st=probe_file_exist(dir_spec);

				if ((rms_ret_st != RMS$_NORMAL) &&
					(rms_ret_st != RMS$_FND) &&
					(rms_ret_st != RMS$_FNF))
								err_sw=2;
				else
					if (rms_ret_st == RMS$_NORMAL)
			{
				stat_ret_st=stat(dir_spec,&file_info);

				if (stat_ret_st == 0)
				{
					err_sw=3;

					if (file_info.st_mode & S_IFDIR)
							strcpy(sysmsg_text,
								vtfm_bgt[80]);
					else
						strcpy(sysmsg_text,
							vtfm_bgt[78]);
				}
				else
				{
					err_sw=2;

					if (stat_ret_st == (-2))
						rms_ret_st=RMS$_PRV;
					else
						rms_ret_st=vaxc$errno;
				}
			}
			else
					if (rms_ret_st == RMS$_FNF)
			{
				strcpy(dir_spec,"[.");
				strcat(strcat(dir_spec,dir_name_w),"]");

				cre_s_str_desc(dir_spec);

				rms_ret_st=LIB$CREATE_DIR(&s_str_desc,&0,
							&0xFFFF,&0xBA08);

				if (rms_ret_st != SS$_CREATED) err_sw=2;
			}
			else
			{
				err_sw=2;

				rms_ret_st=RMS$_DIR;
			}
			}
			else
				err_sw=1;
			}
			else
				err_sw=1;


			if (err_sw)
			{
				if (err_sw == 1)
					strcpy(sysmsg_text,vtfm_bgt[90]);
				else
					if (err_sw == 2)
						get_sysmsg(rms_ret_st,
								sysmsg_text);

				disp_mess(&mess_disp_id,
					vtfm_bgt[8],sysmsg_text,
					(term_row_qua-4)/2+3,
					str_centr_pos(term_col_qua,
							sysmsg_text)-1);

				SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

				SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

				SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}
			else
			{
				SMG$DELETE_VIRTUAL_DISPLAY(&dir_disp_id);
				SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);

				strcpy(cur_dir_parms[dir_sw].find_spec,
							vtfm_bgt[47]);
				strcpy(dir_spec,dir_name_w);
				strcat(dir_spec,vtfm_bgt[49]);
				restore_dir_cont(dir_sw,dir_spec,1);
					return;
			}
		}
	}
	while (1 == 1);
}

void comm_handler(dir_sw)
int	dir_sw;
{
	int	i,
		j,
		k,
		m;

	char	file_spec[3200]={'\0','\0'},
		*str_p;

	switch (key_pr)
	{
		case	VFM_KEY_CTRL_RBRACKET:
				insert_root_dir(command_line,MAX_COMM_LEN-1,&comm_cpos,
						&comm_col,comm_w,1,comm_w_cq);
					break;

		case	SMG$K_TRM_CTRLH:
				if (comm_cpos == 0)
					ring_bell(1);
				else
				{
					if (comm_cpos > (comm_col-1))
					{
					SMG$SET_CURSOR_ABS(&comm_w,&1,&1);

					cre_s_str_desc(
						command_line);
					SMG$PUT_LINE(&comm_w,&s_str_desc);
					}
						comm_cpos=0; comm_col=1;
				}
					break;

		case	SMG$K_TRM_CTRLE:
				if (command_line[comm_cpos] == '\0')
					ring_bell(1);
				else
				{
					i=strlen(command_line);

					if ((i-comm_cpos) <
						(comm_w_cq-(comm_col-1)))
							comm_col=comm_col+
								(i-comm_cpos);
					else
					{
					str_p=command_line+
							(i-(comm_w_cq-1));

					SMG$SET_CURSOR_ABS(&comm_w,&1,&1);

					cre_s_str_desc(str_p);
					SMG$PUT_LINE(&comm_w,&s_str_desc);

						comm_col=comm_w_cq;
					}
						comm_cpos=i;
				}
					break;

		case 	SMG$K_TRM_CTRLU:
				if (comm_cpos == 0)
					ring_bell(1);
				else
				{
					i=strlen(command_line);

				for (j=comm_cpos; j <= i; j++)
					command_line[j-comm_cpos]=
						command_line[j];

					SMG$SET_CURSOR_ABS(&comm_w,&1,&1);

					cre_s_str_desc(
						command_line);
					SMG$PUT_LINE(&comm_w,&s_str_desc);

					comm_cpos=0; comm_col=1;
				}
					break;

		case	SMG$K_TRM_CTRLX:
				command_line[0]='\0';
				comm_cpos=0; comm_col=1; comm_stack_cpos=0;

				SMG$ERASE_DISPLAY(&comm_w);
					break;

		case	SMG$K_TRM_CTRLD:
		case	SMG$K_TRM_CTRLF:
				k=strlen(command_line);

			if (key_pr == SMG$K_TRM_CTRLD)
				strcpy(file_spec,
					cur_dir_parms[dir_sw].dir_spec);
			else
			{
				i=cur_dir_parms[dir_sw].dir_cpos;
				strcpy(file_spec,
					cur_dir_cont[dir_sw][i]->file_spec);
				strcat(file_spec," ");
			}
				m=strlen(file_spec);

		if ((k+m+1 < MAX_COMM_LEN) &&
				((key_pr == SMG$K_TRM_CTRLD) ||
				(cur_dir_cont[dir_sw][i]->file_type >= 0)))
		{
			for (j=k; j >= comm_cpos; j--)
				command_line[j+m]=
					command_line[j];

			str_p=command_line+comm_cpos;
			strncpy(str_p,file_spec,m);
			comm_cpos=comm_cpos+m;

			if (comm_col+m > comm_w_cq)
			{
				j=comm_cpos-comm_w_cq+1;
				str_p=command_line+j;

				SMG$SET_CURSOR_ABS(&comm_w,&1,&1);

				cre_s_str_desc(str_p);
				SMG$PUT_LINE(&comm_w,&s_str_desc);

				comm_col=comm_w_cq;
			}
			else
			{
				cre_s_str_desc(file_spec);
				SMG$INSERT_CHARS(&comm_w,
						&s_str_desc,&1,&comm_col);

				comm_col=comm_col+m;
			}
		}
		else
			ring_bell(1);
					break;

		case	SMG$K_TRM_LEFT:
				if (comm_cpos > 0)
			{
				comm_cpos--;

			if (comm_col > 1)
					comm_col--;
			else
			{
				file_spec[0]=
					command_line[comm_cpos];

				cre_s_str_desc(file_spec);
				SMG$INSERT_CHARS(&comm_w,&s_str_desc,&1,&1);
			}
			}
			else
				ring_bell(1);
					break;

		case	SMG$K_TRM_RIGHT:
				if (command_line[comm_cpos] != '\0')
			{
				comm_cpos++;

			if (comm_col < comm_w_cq)
					comm_col++;
			else
			{
				file_spec[0]=
					command_line[comm_cpos];

				SMG$DELETE_CHARS(&comm_w,&1,&1,&1);

				cre_s_str_desc(file_spec);
				SMG$INSERT_CHARS(&comm_w,
						&s_str_desc,&1,&comm_w_cq);
			}
			}
			else
				ring_bell(1);
					break;

		case	127:				/* DEL-key */
				if (comm_cpos > 0)
			{
				i=comm_cpos;

				do
				{
					command_line[i-1]=
						command_line[i];
					i++;
				}
				while (command_line[i-1] != '\0');

				comm_cpos--;

			if (comm_col > 1)
			{
				comm_col--;

				SMG$DELETE_CHARS(&comm_w,&1,&1,&comm_col);

				i=comm_w_cq-comm_col+1;

			if (strlen(&command_line[comm_cpos]) >= i)
			{
				file_spec[0]=
					command_line[comm_cpos+i-1];

				cre_s_str_desc(file_spec);
				SMG$INSERT_CHARS(&comm_w,
						&s_str_desc,&1,&comm_w_cq);
			}
			}
			}
			else
				ring_bell(1);
					break;

		case	SMG$K_TRM_CTRLV:
		case	SMG$K_TRM_CTRLN:
				switch (key_pr)
			{
			case	SMG$K_TRM_CTRLV:
					comm_stack_cpos++;

					if (comm_stack_cpos > comm_stack_qua)
				{
					command_line[0]='\0';
					comm_stack_cpos=comm_stack_qua+1;
					ring_bell(1);
				}
				else
					strcpy(
						command_line,
					history[comm_stack_cpos-1]);
						break;

			case	SMG$K_TRM_CTRLN:
					comm_stack_cpos--;

					if (comm_stack_cpos < 1)
				{
					command_line[0]='\0';
					comm_stack_cpos=0;
					ring_bell(1);
				}
				else
					strcpy(
						command_line,
					history[comm_stack_cpos-1]);
			}

				SMG$SET_CURSOR_ABS(&comm_w,&1,&1);

				cre_s_str_desc(command_line);
				SMG$PUT_LINE(&comm_w,&s_str_desc);

				comm_cpos=0; comm_col=1;
					break;

		default:
			if (((key_pr > 31) && (key_pr < 127)) ||
				((key_pr > 160) && (key_pr < 256)))
			{
				k=strlen(command_line);

			if (k+2 < MAX_COMM_LEN)
			{
				for (j=k; j >= comm_cpos; j--)
					command_line[j+1]=
						command_line[j];

				comm_cpos++;

				command_line[comm_cpos-1]=key_pr;
				file_spec[0]=key_pr;

				cre_s_str_desc(file_spec);

				if (comm_col < comm_w_cq)
				{
					i=comm_col;
					comm_col++;
				}
				else
				{
					SMG$DELETE_CHARS(&comm_w,&1,&1,&1);

					i=comm_w_cq-1;
				}

				SMG$INSERT_CHARS(&comm_w,&s_str_desc,&1,&i);
			}
			else
				ring_bell(1);
			}
	}
}

int copy_proc(in_file,out_file,diag_disp_id,line_nbr)
char	*in_file,		/* \0-terminated string */
	*out_file;		/* \0-terminated string */
int	diag_disp_id,
	line_nbr;
{
	char	fills_str[96]={'\0'};

	int	i,
		diag_col=2,
		rms_ret_st;

	double	x,
		y,
		z,
		fills_per_io=0,
		disp_fills_qua=0;

	struct	FAB	in_fab,
			out_fab;

#ifdef NAML
	struct	NAML	in_nam,
			out_nam;
#endif

	struct	XABDAT	in_xabdat,
			out_xabdat;

	struct	XABFHC	in_xabfhc,
			out_xabfhc;

	struct	XABSUM	in_xabsum,
			out_xabsum;

	struct	RAB	in_rab,
			out_rab;

	for (i=1; i <= 74; i++)
			strcat(fills_str,"%");

	in_fab=cc$rms_fab;
	in_xabdat=cc$rms_xabdat;
	in_xabfhc=cc$rms_xabfhc;
	in_xabsum=cc$rms_xabsum;
	in_rab=cc$rms_rab;

	in_fab.fab$b_fac=FAB$M_BIO | FAB$M_GET;

#ifdef NAML
	in_nam=cc$rms_naml;

	in_fab.fab$l_fna=(char *)(-1);
	in_fab.fab$b_fns=0;
	in_fab.fab$l_naml=&in_nam;
	in_nam.naml$l_long_filename=in_file;
	in_nam.naml$l_long_filename_size=strlen(in_file);
#else
	in_fab.fab$l_fna=in_file;
	in_fab.fab$b_fns=strlen(in_file);
#endif

	in_fab.fab$w_ifi=0;
	in_fab.fab$l_xab=&in_xabdat;

	in_xabdat.xab$l_nxt=&in_xabfhc;

	in_xabfhc.xab$l_nxt=&in_xabsum;

	in_rab.rab$l_fab=&in_fab;
	in_rab.rab$l_bkt=0;
	in_rab.rab$l_ubf=rec_buff;
	in_rab.rab$w_usz=REC_BUFF_SIZE*512;
	in_rab.rab$w_isi=0;

	rms_ret_st=SYS$OPEN(&in_fab);

	if (rms_ret_st == RMS$_NORMAL)
	{
		SYS$CONNECT(&in_rab);

		x=74;
		y=REC_BUFF_SIZE*512;
		z=in_xabfhc.xab$l_ebk-1;
		z=z*512+in_xabfhc.xab$w_ffb;

		if (z) fills_per_io=x*y/z;

	out_fab=in_fab;
	out_xabdat=cc$rms_xabdat;
	out_xabfhc=in_xabfhc;
	out_xabsum=in_xabsum;
	out_rab=in_rab;

	out_fab.fab$b_fac=FAB$M_BIO | FAB$M_PUT;

#ifdef NAML
	out_nam=cc$rms_naml;

	out_fab.fab$l_naml=&out_nam;
	out_nam.naml$l_long_filename=out_file;
	out_nam.naml$l_long_filename_size=strlen(out_file);
#else
	out_fab.fab$l_fna=out_file;
	out_fab.fab$b_fns=strlen(out_file);
#endif

	out_fab.fab$w_ifi=0;
	out_fab.fab$l_xab=&out_xabdat;

	out_xabdat.xab$q_cdt=in_xabdat.xab$q_cdt;
	out_xabdat.xab$l_nxt=&out_xabfhc;

	out_xabfhc.xab$l_nxt=&out_xabsum;

	out_rab.rab$l_fab=&out_fab;
	out_rab.rab$l_bkt=0;
	out_rab.rab$l_rbf=rec_buff;
	out_rab.rab$w_isi=0;

	rms_ret_st=SYS$CREATE(&out_fab);

	if (rms_ret_st == RMS$_NORMAL)
	{
		SYS$CONNECT(&out_rab);

	do
	{
		rms_ret_st=SYS$READ(&in_rab);

	if (rms_ret_st == RMS$_NORMAL)
	{
		out_rab.rab$w_rsz=in_rab.rab$w_rsz;

		rms_ret_st=SYS$WRITE(&out_rab);

		if (rms_ret_st == RMS$_NORMAL)
		{
			disp_fills_qua=disp_fills_qua+fills_per_io;

			if ((disp_fills_qua >= 1) && (diag_col < 76))
			{
				i=floor(disp_fills_qua);
				disp_fills_qua=disp_fills_qua-i;

				if (i > 76-diag_col)
						i=76-diag_col;

				fills_str[i]='\0';

				cre_s_str_desc(fills_str);
				SMG$PUT_CHARS(&diag_disp_id,
					&s_str_desc,&line_nbr,&diag_col);
				color_file_line(diag_disp_id,line_nbr);

				fills_str[i]='%'; diag_col=diag_col+i;

				SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}
		}
	}
	}
	while (rms_ret_st == RMS$_NORMAL);

		SYS$CLOSE(&out_fab);

		if (rms_ret_st == RMS$_EOF)
		{
			if (diag_col < 76)
			{
				fills_str[76-diag_col]='\0';

				cre_s_str_desc(fills_str);
				SMG$PUT_CHARS(&diag_disp_id,
					&s_str_desc,&line_nbr,&diag_col);
				color_file_line(diag_disp_id,line_nbr);

				SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}

			rms_ret_st=0;
		}
	}
	else
		if (rms_ret_st == RMS$_CRE)
		{
			rms_ret_st=out_fab.fab$l_stv;

			if ((rms_ret_st == SS$_BADFILENAME) ||
					(rms_ret_st == SS$_BADFILEVER))
							rms_ret_st=RMS$_SYN;
		}

		SYS$CLOSE(&in_fab);
	}

	return rms_ret_st;
}

int copmov_subdir_tree(bgt_did_pp,file_did_pp,
				src_subdir_spec,dest_subdir_spec,corm_sw)
char	src_subdir_spec[],	/* \0-terminated string */
	dest_subdir_spec[];	/* \0-terminated string */
int	*bgt_did_pp,
	*file_did_pp,
	corm_sw;	/* 0 - Copy files, Other - Move files via Copy */
{
	int	i,
		src_l,
		dest_l,
		err_sw,
		c_text=0,
		stat_ret_st,
		rms_ret_st,
		sd_rms_ret_st,
		cmsd_ret_st,
		cok_disp_id,
		mess_disp_id;

	char	sysmsg_text[1000],
		file_spec[4000],
		find_spec[4000],
		fspec[4000];

	struct	dsc$descriptor_s all_s_str_desc;
	struct	stat x_file_info;

	struct	FAB 	src_fab;

#ifdef NAML
	struct	NAML 	src_nam;
#endif

	src_l =strlen(src_subdir_spec);
	dest_l=strlen(dest_subdir_spec);

	strcat(strcpy(find_spec,src_subdir_spec),vtfm_bgt[47]);
	cre_s_str_desc(find_spec);
	all_s_str_desc=s_str_desc;

	SMG$ERASE_CHARS(file_did_pp,&74,&1,&1);
	color_file_line(*file_did_pp,2);
	SMG$ERASE_CHARS(bgt_did_pp,&76,&3,&1);
	color_file_line(*bgt_did_pp,3);
	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

	i=0;

	do
	{
		cmsd_ret_st=0;

		rms_ret_st=LIB$FIND_FILE(&all_s_str_desc,&d_str_desc,
					&c_text,0,0,0,&LIB$M_FIL_LONG_NAMES);

	switch (rms_ret_st)
	{
		case	RMS$_NORMAL:
				i++; err_sw=0;

			if (i == 1)
			{
			        SMG$SET_CURSOR_ABS(bgt_did_pp,&1,&1);

				cre_s_str_desc(src_subdir_spec);
				SMG$PUT_LINE(bgt_did_pp,&s_str_desc);
				color_file_line(*bgt_did_pp,1);

				SMG$ERASE_CHARS(file_did_pp,&76,&1,&1);
				color_file_line(*file_did_pp,2);
        			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}
				strncpy(file_spec,
					d_str_desc.dsc$a_pointer,
					d_str_desc.dsc$w_length);
				file_spec[d_str_desc.dsc$w_length]='\0';

				stat_ret_st=stat(file_spec,&file_info);

		if (stat_ret_st == 0)
		{
			if (file_info.st_mode & S_IFDIR)
			{
				strcpy(fspec,dest_subdir_spec);

				sys_file_scan(file_spec);

				strcat(strcat(strcat(fspec,
						fspec_item[4].name),
							vtfm_bgt[26]),";1");

				sd_rms_ret_st=probe_file_exist(fspec);

				if ((sd_rms_ret_st != RMS$_NORMAL) &&
					(sd_rms_ret_st != RMS$_FND) &&
					(sd_rms_ret_st != RMS$_FNF))
								err_sw=1;
				else
					if (sd_rms_ret_st == RMS$_NORMAL)
			{
				x_file_info=file_info;

				stat_ret_st=stat(fspec,&file_info);

				if (stat_ret_st == 0)
				{
					if (file_info.st_mode & S_IFDIR)
					{
						strcpy(dest_subdir_spec+
								dest_l-1,".");
						strcat(strcat(dest_subdir_spec,
							fspec_item[4].name),
									"]");
						file_info=x_file_info;
					}
					else
					{
						err_sw=(-1);

						strcpy(sysmsg_text,
							vtfm_bgt[78]);
					}
				}
				else
				{
					err_sw=1;

					if (stat_ret_st == (-2))
						sd_rms_ret_st=RMS$_PRV;
					else
						sd_rms_ret_st=vaxc$errno;
				}
			}
			else
					if (sd_rms_ret_st == RMS$_FNF)
			{
				strcpy(dest_subdir_spec+dest_l-1,".");
				strcat(strcat(dest_subdir_spec,
						fspec_item[4].name),"]");

				cre_s_str_desc(dest_subdir_spec);

				sd_rms_ret_st=LIB$CREATE_DIR(&s_str_desc,&0,
							&0xFFFF,&0xBA08);

				if (sd_rms_ret_st != SS$_CREATED)
				{
					err_sw=1;

					strcpy(dest_subdir_spec+dest_l-1,"]");
				}
			}
			else
			{
				err_sw=1;

				sd_rms_ret_st=RMS$_DIR;
			}

			if (err_sw == 0)
			{
				strcpy(src_subdir_spec+src_l-1,".");
				strcat(strcat(src_subdir_spec,
						fspec_item[4].name),"]");

				x_file_info=file_info;

				cmsd_ret_st=copmov_subdir_tree(bgt_did_pp,
						file_did_pp,src_subdir_spec,
						dest_subdir_spec,corm_sw);

				file_info=x_file_info;

				strcpy(src_subdir_spec+src_l-1,"]");
				strcpy(dest_subdir_spec+dest_l-1,"]");

			if (cmsd_ret_st != (-1))
			{
			        SMG$SET_CURSOR_ABS(bgt_did_pp,&1,&1);

				cre_s_str_desc(src_subdir_spec);
				SMG$PUT_LINE(bgt_did_pp,&s_str_desc);
				color_file_line(*bgt_did_pp,1);

				if ((cmsd_ret_st) && (cmsd_ret_st != RMS$_DNF))
				{
					sd_rms_ret_st=cmsd_ret_st;
					err_sw=1;
				}
			}
                        }
			}

			if ((err_sw == 0) && (cmsd_ret_st != (-1)))
			{
				sys_file_scan(file_spec);

				strcat(strcat(strcat(strcpy(fspec,
							dest_subdir_spec),
							fspec_item[4].name),
							fspec_item[5].name),
							fspec_item[6].name);

				if ((corm_sw) ||
					(!(file_info.st_mode & S_IFDIR)))
			{
				cre_s_str_desc(fspec+dest_l);
				SMG$PUT_LINE(file_did_pp,&s_str_desc);
				color_file_line(*file_did_pp,2);

                		SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}

				if (!(file_info.st_mode & S_IFDIR))
					err_sw=copy_proc(file_spec,fspec,
								*bgt_did_pp,3);

			if (err_sw)
			{
				sd_rms_ret_st=err_sw;
				err_sw=(-2);
			}
			else
			{

				if (!(file_info.st_mode & S_IFDIR))
			{
				SMG$ERASE_CHARS(bgt_did_pp,&76,&3,&1);
				color_file_line(*bgt_did_pp,3);
        			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}

				if (corm_sw)
			{
				src_fab=cc$rms_fab;

			#ifdef NAML
				src_nam=cc$rms_naml;

				src_fab.fab$l_fna=(char *)(-1);
				src_fab.fab$b_fns=0;
				src_fab.fab$l_naml=&src_nam;
				src_nam.naml$l_long_filename=file_spec;
				src_nam.naml$l_long_filename_size=
							strlen(file_spec);
			#else
				src_fab.fab$l_fna=file_spec;
				src_fab.fab$b_fns=strlen(file_spec);
			#endif

				src_fab.fab$w_ifi=0;

				sd_rms_ret_st=SYS$ERASE(&src_fab);

				if (sd_rms_ret_st != RMS$_NORMAL)
				{
					err_sw=(-2);

					if (sd_rms_ret_st == RMS$_MKD)
						sd_rms_ret_st=
							src_fab.fab$l_stv;
				}
			}
			}
			}
		}
		else
		{
			err_sw=1;

			if (stat_ret_st == (-2))
					sd_rms_ret_st=RMS$_PRV;
			else
				sd_rms_ret_st=vaxc$errno;
		}

		if (cmsd_ret_st != (-1))
		{
			cmsd_ret_st=0;

			if (abs(err_sw) == 1)
		{
			sys_file_scan(file_spec);

			strcat(strcat(strcpy(fspec,
					fspec_item[4].name),
					fspec_item[5].name),
					fspec_item[6].name);

			cre_s_str_desc(fspec);
			SMG$PUT_LINE(file_did_pp,&s_str_desc);
			color_file_line(*file_did_pp,2);

                	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		}

		if (err_sw)
		{
			if (err_sw != (-1))
				get_sysmsg(sd_rms_ret_st,sysmsg_text);

			disp_mess(&mess_disp_id,
				vtfm_bgt[8],sysmsg_text,
				(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,sysmsg_text)-1);

			SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

			SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			cok_handler(&cok_disp_id,"",
				vtfm_bgt[75],(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,vtfm_bgt[75])-1,1);

			SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);

			SMG$ERASE_CHARS(bgt_did_pp,&76,&3,&1);
			color_file_line(*bgt_did_pp,3);
       			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			if (key_pr != SMG$K_TRM_CR) cmsd_ret_st=(-1);
		}
		}
				break;
		case	RMS$_FNF:
		case	RMS$_NMF:
				break;
		default:
				cmsd_ret_st=rms_ret_st;
	}
	}
	while ((cmsd_ret_st == 0) &&
		(rms_ret_st != RMS$_FNF) && (rms_ret_st != RMS$_NMF));

	LIB$FIND_FILE_END(&c_text);

	return cmsd_ret_st;
}

int get_phys_disk_name(disk_name,phys_disk_name)
char	*disk_name,		/* \0-terminated string */
	phys_disk_name[];	/* \0-terminated string */
{
	int	dev_class,
		sys_ret_st;

	cre_s_str_desc(disk_name);

	sys_ret_st=LIB$GETDVI(&DVI$_DEVCLASS,
				0,&s_str_desc,&dev_class);

	if (sys_ret_st == SS$_NORMAL)
	{
		if (dev_class == DC$_DISK)
		{
			LIB$GETDVI(&DVI$_ALLDEVNAM,
					0,&s_str_desc,0,&d_str_desc);

			strncpy(phys_disk_name,
				d_str_desc.dsc$a_pointer,
					d_str_desc.dsc$w_length);

			phys_disk_name[d_str_desc.dsc$w_length]='\0';
		}
		else
			sys_ret_st=RMS$_DEV;
	}
	else
		if (sys_ret_st == SS$_NOSUCHDEV)
					sys_ret_st=RMS$_DNR;

	return sys_ret_st;
}

void copy_renmov_files(dir_sw,corm_sw)
int	dir_sw,
	corm_sw;	/* 0 - Copy files, 1 - RenMov files */
{
	int	i,
		dest_l,
		alt_dir,
		err_sw,
		sel_fqua,
		corm_fqua=0,
		stat_ret_st,
		sys_ret_st,
		rms_ret_st,
		cmsd_ret_st,
		bgt_disp_id,
		file_disp_id,
		cok_disp_id,
		mess_disp_id;

	char	dir_spec_w[4000],
		src_phys_disk_name[100],
		dest_phys_disk_name[100],
		src_subdir_spec[3200],
		dest_subdir_spec[4000],
		file_spec[800],
		fspec[4000],
		sysmsg_text[1000],
		f_name[800],
		f_ext[800],
		f_ver[800],
		*s_brack_p,
		*d_brack_p;

	struct	dsc$descriptor_s inp_file_desc;
	struct	dsc$descriptor_s out_file_desc;
	struct	stat x_file_info;

	struct	FAB 	src_fab,
			dest_fab;

#ifdef NAML
	struct	NAML 	src_nam,
			dest_nam;
#endif

	i=cur_dir_parms[dir_sw].dir_cpos;

	if (cur_dir_parms[dir_sw].sel_fqua)
	{
		if (corm_sw)
			sprintf(sysmsg_text,"%s %u %s",vtfm_bgt[81],
				cur_dir_parms[dir_sw].sel_fqua,vtfm_bgt[83]);
		else
			sprintf(sysmsg_text,"%s %u %s",vtfm_bgt[86],
				cur_dir_parms[dir_sw].sel_fqua,vtfm_bgt[83]);

		if (cur_dir_parms[dir_sw].sel_fqua > 1)
					strcat(sysmsg_text,"S");

		strcat(sysmsg_text,vtfm_bgt[84]);
	}
	else
		if (cur_dir_cont[dir_sw][i]->file_type >= 0)
	{
		if (corm_sw)
			sprintf(sysmsg_text,"%s%s%s",vtfm_bgt[81],
					vtfm_bgt[82],vtfm_bgt[84]);
		else
			sprintf(sysmsg_text,"%s%s%s",vtfm_bgt[86],
					vtfm_bgt[82],vtfm_bgt[84]);
	}
	else
	{
		ring_bell(1);
		return;
	}

	alt_dir=(dir_sw+1)%2;

	strcpy(dir_spec_w,cur_dir_parms[alt_dir].dir_spec);
	strcat(dir_spec_w,vtfm_bgt[47]);

	cre_paste_filew(&bgt_disp_id,&file_disp_id,sysmsg_text);

	do
	{
		input_w_line(file_disp_id,1,dir_spec_w,4000);
		fspec_remsp(dir_spec_w);

		if ((key_pr == VFM_KEY_ESC) ||
			((key_pr == SMG$K_TRM_CR) &&
				(strlen(dir_spec_w) == 0)))
	{
		SMG$DELETE_VIRTUAL_DISPLAY(&file_disp_id);
		SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);
				return;
	}
	else
	{
		SMG$SET_CURSOR_ABS(&file_disp_id,&1,&1);
		cre_s_str_desc(dir_spec_w);
		SMG$PUT_LINE(&file_disp_id,&s_str_desc);
		color_file_line(file_disp_id,2);

		SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

		strcpy(dest_subdir_spec,dir_spec_w);

		err_sw=scan_file_spec(dir_sw,dest_subdir_spec,
						f_name,f_ext,f_ver,1);

	if (err_sw == 0)
	{
		dest_l=strlen(dest_subdir_spec);

		s_brack_p=strchr(cur_dir_parms[dir_sw].dir_spec,'[');
		d_brack_p=strchr(dest_subdir_spec,'[');
		*s_brack_p=*d_brack_p='\0';

		sys_ret_st=get_phys_disk_name(cur_dir_parms[dir_sw].dir_spec,
							src_phys_disk_name);

		sys_ret_st=get_phys_disk_name(dest_subdir_spec,
							dest_phys_disk_name);

					/* Diff dev - RenMov via Copy */
		if ((corm_sw) &&
			(strcmp(src_phys_disk_name,dest_phys_disk_name)))
								corm_sw=(-1);

		*s_brack_p=*d_brack_p='[';

		if (cur_dir_parms[dir_sw].sel_fqua == 0)
			cur_dir_cont[dir_sw][i]->file_selp='*';

		sel_fqua=cur_dir_parms[dir_sw].sel_fqua;

		i=(-1);

		do
			i++;
		while (cur_dir_cont[dir_sw][i]->file_selp != '*');

		if (corm_sw)
			disp_w_label(bgt_disp_id,vtfm_bgt[85],SMG$K_TOP,
					str_centr_pos(78,vtfm_bgt[85]));
		else
			disp_w_label(bgt_disp_id,vtfm_bgt[88],SMG$K_TOP,
					str_centr_pos(78,vtfm_bgt[88]));
	do
	{
		cmsd_ret_st=0;

		if (cur_dir_cont[dir_sw][i]->file_selp == '*')
		{
			sel_fqua--; err_sw=0;

			strcpy(file_spec,cur_dir_cont[dir_sw][i]->file_spec);

			stat_ret_st=stat(file_spec,&file_info);

		if (stat_ret_st == 0)
		{
			sys_file_scan(file_spec);

			if ((corm_sw != 1) &&
				(file_info.st_mode & S_IFDIR))
		{
				strcpy(fspec,dest_subdir_spec);

				if (strchr(f_name,'*'))
					strcat(fspec,fspec_item[4].name);
				else
					strcat(fspec,f_name);

				strcat(strcat(fspec,vtfm_bgt[26]),";1");

				sys_file_scan(fspec);

				rms_ret_st=probe_file_exist(fspec);

				if ((rms_ret_st != RMS$_NORMAL) &&
					(rms_ret_st != RMS$_FND) &&
					(rms_ret_st != RMS$_FNF))
								err_sw=1;
				else
					if (rms_ret_st == RMS$_NORMAL)
			{
				x_file_info=file_info;

				stat_ret_st=stat(fspec,&file_info);

				if (stat_ret_st == 0)
				{
					if (file_info.st_mode & S_IFDIR)
					{

						strcpy(dest_subdir_spec+
								dest_l-1,".");
						strcat(strcat(dest_subdir_spec,
							fspec_item[4].name),
									"]");

						file_info=x_file_info;
					}
					else
					{
						err_sw=(-1);

						strcpy(sysmsg_text,
							vtfm_bgt[78]);
					}
				}
				else
				{
					err_sw=1;

					if (stat_ret_st == (-2))
						rms_ret_st=RMS$_PRV;
					else
						rms_ret_st=vaxc$errno;
				}
			}
			else
					if (rms_ret_st == RMS$_FNF)
			{
				strcpy(dest_subdir_spec+dest_l-1,".");
				strcat(strcat(dest_subdir_spec,
						fspec_item[4].name),"]");

				cre_s_str_desc(dest_subdir_spec);

				rms_ret_st=LIB$CREATE_DIR(&s_str_desc,&0,
							&0xFFFF,&0xBA08);

				if (rms_ret_st != SS$_CREATED)
				{
					err_sw=1;

					strcpy(dest_subdir_spec+dest_l-1,"]");
				}
				else
					corm_fqua++;
			}
			else
			{
				err_sw=1;

				rms_ret_st=RMS$_DIR;
			}

			if (err_sw == 0)
			{
				sys_file_scan(file_spec);

				strcat(strcat(strcpy(src_subdir_spec,
					"[."),fspec_item[4].name),"]");

				x_file_info=file_info;

				cmsd_ret_st=copmov_subdir_tree(&bgt_disp_id,
						&file_disp_id,src_subdir_spec,
						dest_subdir_spec,corm_sw);

				file_info=x_file_info;

				strcpy(dest_subdir_spec+dest_l-1,"]");

			if (cmsd_ret_st != (-1))
			{
				SMG$ERASE_CHARS(&bgt_disp_id,&76,&1,&1);
				color_file_line(bgt_disp_id,1);
			        SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

				if ((cmsd_ret_st) && (cmsd_ret_st != RMS$_DNF))
				{
					rms_ret_st=cmsd_ret_st;
					err_sw=1;
				}
			}
			}
		}
		else
		{
			if (strchr(f_name,'*'))
				strcat(dest_subdir_spec,fspec_item[4].name);
			else
				strcat(dest_subdir_spec,f_name);

			if (strchr(f_ext,'*'))
				strcat(dest_subdir_spec,fspec_item[5].name);
			else
				strcat(dest_subdir_spec,f_ext);

			if (strchr(f_ver,'*'))
				strcat(dest_subdir_spec,fspec_item[6].name);
			else
				strcat(dest_subdir_spec,f_ver);
		}

		if ((err_sw == 0) && (cmsd_ret_st != (-1)))
		{
				if ((corm_sw) ||
					(!(file_info.st_mode & S_IFDIR)))
			{
				cre_s_str_desc(file_spec);
				SMG$PUT_LINE(&file_disp_id,&s_str_desc);
				color_file_line(file_disp_id,2);

                		SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
			}

				if ((corm_sw != 1) &&
					(!(file_info.st_mode & S_IFDIR)))
			{
				err_sw=copy_proc(file_spec,dest_subdir_spec,
								bgt_disp_id,3);

				if (err_sw)
				{
					rms_ret_st=err_sw;
					err_sw=(-2);
				}
				else
				{
					SMG$ERASE_CHARS(&bgt_disp_id,
								&76,&3,&1);
					color_file_line(bgt_disp_id,3);
        				SMG$SET_CURSOR_ABS(&comm_w,
								&1,&comm_col);
					corm_fqua++;
				}
			}
			else
				if (corm_sw == 1)
			{
				src_fab=cc$rms_fab;

			#ifdef NAML
				src_nam=cc$rms_naml;

				src_fab.fab$l_fna=(char *)(-1);
				src_fab.fab$b_fns=0;
				src_fab.fab$l_naml=&src_nam;
				src_nam.naml$l_long_filename=file_spec;
				src_nam.naml$l_long_filename_size=
							strlen(file_spec);
			#else
				src_fab.fab$l_fna=file_spec;
				src_fab.fab$b_fns=strlen(file_spec);
			#endif

				src_fab.fab$w_ifi=0;

				dest_fab=cc$rms_fab;

			#ifdef NAML
				dest_nam=cc$rms_naml;

				dest_fab.fab$l_fna=(char *)(-1);
				dest_fab.fab$b_fns=0;
				dest_fab.fab$l_naml=&dest_nam;
				dest_nam.naml$l_long_filename=dest_subdir_spec;
				dest_nam.naml$l_long_filename_size=
						strlen(dest_subdir_spec);
			#else
				dest_fab.fab$l_fna=dest_subdir_spec;
				dest_fab.fab$b_fns=strlen(dest_subdir_spec);
			#endif

				dest_fab.fab$w_ifi=0;

				rms_ret_st=SYS$RENAME(&src_fab,0,0,&dest_fab);

				if (rms_ret_st != RMS$_NORMAL)
				{
					err_sw=(-2);

					if ((rms_ret_st == RMS$_CRE) ||
						(rms_ret_st == RMS$_ENT) ||
						(rms_ret_st == RMS$_RMV))
							rms_ret_st=
							src_fab.fab$l_stv;
				}
				else
					corm_fqua++;
			}

				if ((err_sw == 0) && (corm_sw == (-1)))
			{
				src_fab=cc$rms_fab;

			#ifdef NAML
				src_nam=cc$rms_naml;

				src_fab.fab$l_fna=(char *)(-1);
				src_fab.fab$b_fns=0;
				src_fab.fab$l_naml=&src_nam;
				src_nam.naml$l_long_filename=file_spec;
				src_nam.naml$l_long_filename_size=
							strlen(file_spec);
			#else
				src_fab.fab$l_fna=file_spec;
				src_fab.fab$b_fns=strlen(file_spec);
			#endif

				src_fab.fab$w_ifi=0;

				rms_ret_st=SYS$ERASE(&src_fab);

				if (rms_ret_st != RMS$_NORMAL)
				{
					err_sw=(-2);

					if (rms_ret_st == RMS$_MKD)
						rms_ret_st=
							src_fab.fab$l_stv;
				}
				else
					corm_fqua++;
			}
		}
			strcpy(dest_subdir_spec+dest_l-1,"]");
		}
		else
		{
			err_sw=1;

			if (stat_ret_st == (-2))
					rms_ret_st=RMS$_PRV;
			else
				rms_ret_st=vaxc$errno;
		}

		if (cmsd_ret_st != (-1))
		{
			cmsd_ret_st=0;

			if (abs(err_sw) == 1)
		{
			cre_s_str_desc(file_spec);
			SMG$PUT_LINE(&file_disp_id,&s_str_desc);
			color_file_line(file_disp_id,2);

                	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
		}

		if (err_sw)
		{
			if (cur_dir_parms[dir_sw].sel_fqua == 0)
				cur_dir_cont[dir_sw][i]->file_selp=' ';

			if (err_sw != (-1))
				get_sysmsg(rms_ret_st,sysmsg_text);

			disp_mess(&mess_disp_id,
				vtfm_bgt[8],sysmsg_text,
				(term_row_qua-4)/2+3,
				str_centr_pos(term_col_qua,sysmsg_text)-1);

			SMG$READ_KEYSTROKE(&keyb_id,&key_pr);

			SMG$DELETE_VIRTUAL_DISPLAY(&mess_disp_id);

			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

			if (sel_fqua > 0)
			{
				cok_handler(&cok_disp_id,"",
					vtfm_bgt[75],(term_row_qua-4)/2+3,
					str_centr_pos(term_col_qua,
							vtfm_bgt[75])-1,1);

				SMG$DELETE_VIRTUAL_DISPLAY(&cok_disp_id);

				SMG$ERASE_CHARS(&bgt_disp_id,&76,&3,&1);
				color_file_line(bgt_disp_id,3);
        			SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);

				if (key_pr != SMG$K_TRM_CR) sel_fqua=0;
			}
		}
		else
		{
			cur_dir_cont[dir_sw][i]->file_selp=' ';

			if (cur_dir_parms[dir_sw].sel_fqua)
				cur_dir_parms[dir_sw].sel_fqua--;
		}
		}
		else
			if (cur_dir_parms[dir_sw].sel_fqua == 0)
				cur_dir_cont[dir_sw][i]->file_selp=' ';
		}
			i++;
	}
	while ((cmsd_ret_st == 0) && (sel_fqua > 0));

		SMG$DELETE_VIRTUAL_DISPLAY(&file_disp_id);
		SMG$DELETE_VIRTUAL_DISPLAY(&bgt_disp_id);

	if (corm_fqua)
	{
		str_toupper(dest_subdir_spec);

		if (strcmp(dest_subdir_spec,
			cur_dir_parms[alt_dir].dir_spec) == 0)
				strcpy(cur_dir_parms[alt_dir].find_spec,
								vtfm_bgt[47]);
		else if (strcmp(dest_subdir_spec,
			cur_dir_parms[dir_sw].dir_spec) == 0)
				strcpy(cur_dir_parms[dir_sw].find_spec,
								vtfm_bgt[47]);
		restore_dir_cont(dir_sw,"",1);
	}
		return;
	}
	}
	}
	while (1 == 1);
}

void fkey_desc(fkey_win_rqua)
int	fkey_win_rqua;
{
	int	i,
		a_row,
		a_col,
		fkey_disp_id,
		pak_disp_id;


	SMG$CREATE_VIRTUAL_DISPLAY(&fkey_win_rqua,&68,&fkey_disp_id,
				&SMG$M_BORDER,&SMG$M_REVERSE);

	SMG$CREATE_VIRTUAL_DISPLAY(&1,&18,&pak_disp_id,
				&NO_BORDER,&SMG$M_NORMAL);

	for (i=1; i <= fkey_win_rqua; i++)
	{
		cre_s_str_desc(vtfm_bgt[92+i]);
		SMG$PUT_CHARS(&fkey_disp_id,&s_str_desc,&i,&1);
	}

	disp_w_label(fkey_disp_id,vtfm_bgt[92],SMG$K_TOP,
				str_centr_pos(70,vtfm_bgt[92]));

	cre_s_str_desc(vtfm_bgt[8]);
	SMG$PUT_LINE(&pak_disp_id,&s_str_desc);

	a_row=(term_row_qua-fkey_win_rqua)/2+1;

	a_col=(term_col_qua-68)/2+1;

	SMG$PASTE_VIRTUAL_DISPLAY(&fkey_disp_id,&pstb_id,&a_row,&a_col);

	a_row=a_row+fkey_win_rqua;

	SMG$PASTE_VIRTUAL_DISPLAY(&pak_disp_id,&pstb_id,&a_row,&a_col);

	redraw_dialog(&fkey_disp_id,&pak_disp_id);
	SMG$SET_CURSOR_ABS(&comm_w,&1,&comm_col);
	if (has_color(C_POPUP))
		color_popup(fkey_disp_id,a_row-fkey_win_rqua,a_col,fkey_win_rqua,68);
	else if (colors_enabled) SMG$FLUSH_BUFFER(&pstb_id);

	read_dialog_key();

	SMG$DELETE_VIRTUAL_DISPLAY(&pak_disp_id);

	SMG$DELETE_VIRTUAL_DISPLAY(&fkey_disp_id);
}

int parse_file_spec(file_spec)
char	*file_spec;		/* \0-terminated string */
{
	int	tpa_ret_st;

	struct	tpadef	tpa_arg_block;

	tpa_arg_block.tpa$l_count=TPA$K_COUNT0;
	tpa_arg_block.tpa$l_stringcnt=strlen(file_spec);
	tpa_arg_block.tpa$l_stringptr=(int)file_spec;

	tpa_ret_st=LIB$TABLE_PARSE(&tpa_arg_block,
				&FSPEC_ST_TBL,&FSPEC_KW_TBL);

	return tpa_ret_st;
}

int fspec_for_cmp(in_fspec,out_fspec,UCS2_sw)
char	in_fspec[],		/* \0-terminated string */
	out_fspec[];		/* \0-terminated string */
int	UCS2_sw;
{
	int	i=(-1),
		i_j=0,
		m_j,
		k,
		l,
		m=0,
		n;

	m_j=UCS2_sw%2;

	do
	{
		i+=i_j+1; i_j=0;

	if (UCS2_sw)
	{
		if (in_fspec[i])
	{
		out_fspec[m]=0;

		if (in_fspec[i] == '^')
		{

			if (in_fspec[i+1] == 'U')
		{
			out_fspec[m+1]=0;

			for (n=0; n <= 1; n++)
				for (k=3+2*n; k >= 2+2*n; k--)
				{
					if (isdigit(in_fspec[i+k]))
								l=48;
					else
						if (isupper(in_fspec[i+k]))
									l=55;
					else
						l=87;

					out_fspec[m+n]=out_fspec[m+n]+
						pow(16,(k-1)%2)*
							(in_fspec[i+k]-l);
				}

				i_j=5;
		}
		else
		{
			if (isxdigit(in_fspec[i+1]))
			{
				out_fspec[m+1]=0;

				for (k=2; k >= 1; k--)
				{
					if (isdigit(in_fspec[i+k]))
								l=48;
					else
						if (isupper(in_fspec[i+k]))
									l=55;
					else
						l=87;

					out_fspec[m+1]=out_fspec[m+1]+
						pow(16,k%2)*(in_fspec[i+k]-l);
				}

				i_j=2;
			}
			else
			{
				if (in_fspec[i+1] == '_')
						out_fspec[m+1]=' ';
				else
					out_fspec[m+1]=in_fspec[i+1];

				i_j=1;
			}
		}
		}
		else
			out_fspec[m+1]=in_fspec[i];
	}
	else
		out_fspec[m]=out_fspec[m+1]=0;
	}
	else
	{
		if (in_fspec[i] == '^')
		{
			if (isxdigit(in_fspec[i+1]))
			{
				out_fspec[m]=0;

				for (k=2; k >= 1; k--)
				{
					if (isdigit(in_fspec[i+k]))
								l=48;
					else
						if (isupper(in_fspec[i+k]))
									l=55;
					else
						l=87;

					out_fspec[m]=out_fspec[m]+
						pow(16,k%2)*(in_fspec[i+k]-l);
				}

				i_j=2;
			}
			else
			{
				if (in_fspec[i+1] == '_')
						out_fspec[m]=' ';
				else
					out_fspec[m]=in_fspec[i+1];

				i_j=1;
			}
		}
		else
			out_fspec[m]=in_fspec[i];
	}
		m+=m_j+1;
	}
	while (in_fspec[i]);

 	return m;
}

void restore_envir()
{
	char	mark[5]={'\0','\0','\0','\0','\0'},
		dir_name[3200],
		dname[3200];

	int	i,
		cwd_ok,
		restore_cursor=1,
		alt_dir,
		bdate,
		err_sw=1;

	struct	tag_dir_cont	rest_cur_dir_cont[2];

	FILE	*cfg_file;

	full_panel=0;
	cfg_file=fopen(VFM_ENV_FILE,"rb");

	if (cfg_file &&
		(fread(mark,4,1,cfg_file) == 1) &&
		(fread(&bdate,4,1,cfg_file) == 1) &&
		(fread(&pan_orient,4,1,cfg_file) == 1) &&
		(fread(&oper_dir,4,1,cfg_file) == 1) &&
		(fread(&fsm_unit,4,1,cfg_file) == 1) &&
		(fread(&cur_dir_parms[0],
			sizeof(struct tag_dir_parms),1,cfg_file) == 1) &&
		(fread(&rest_cur_dir_cont[0],
			sizeof(struct tag_dir_cont),1,cfg_file) == 1) &&
		(fread(&cur_dir_parms[1],
			sizeof(struct tag_dir_parms),1,cfg_file) == 1) &&
		(fread(&rest_cur_dir_cont[1],
			sizeof(struct tag_dir_cont),1,cfg_file) == 1) &&
		(strcmp(mark,"VTfm") == 0) && (bdate == 0x17071952) &&
		((pan_orient == 0) || (pan_orient == 1)) &&
		((oper_dir == 0) || (oper_dir == 1)) &&
		((fsm_unit == 0) || (fsm_unit == 1)))
	{
		/* Older environment files end before the optional Ctrl+A flag. */
		if (fread(&full_panel,4,1,cfg_file)!=1 || full_panel!=1)
			full_panel=0;
		fclose(cfg_file);
		err_sw=0;
	}
	else
		if (cfg_file)
			fclose(cfg_file);

	/* Use the DCL default before VTfm changes the process directory. */
	cwd_ok=(getcwd(dir_name,sizeof(dir_name),1) != NULL);
	if (cwd_ok)
	{
		chg_dir_brack_comma(dir_name);
		str_toupper(dir_name);
		cwd_ok=(strstr(dir_name,":[") != NULL &&
			dir_name[strlen(dir_name)-1] == ']');
	}

	if (err_sw)
	{
		pan_orient=oper_dir=0; fsm_unit=1;

		for (i=0; i <= 1; i++)
		{
			strcpy(cur_dir_parms[i].dir_spec,
				cwd_ok ? dir_name : getenv("HOME"));
			strcpy(cur_dir_parms[i].find_spec,vtfm_bgt[47]);
			strcpy(cur_dir_parms[i].sel_spec,vtfm_bgt[47]);
			cur_dir_parms[i].dir_cpos=0;
		}
	}

	for (i=0; i <= 1; i++)
	{
		chg_dir_brack_comma(cur_dir_parms[i].dir_spec);
		str_toupper(cur_dir_parms[i].dir_spec);
	}

	/* A filter and cursor from another directory are not valid here. */
	if (!err_sw && cwd_ok &&
		strcmp(cur_dir_parms[oper_dir].dir_spec,dir_name) != 0)
	{
		strcpy(cur_dir_parms[oper_dir].dir_spec,dir_name);
		strcpy(cur_dir_parms[oper_dir].find_spec,vtfm_bgt[47]);
		strcpy(cur_dir_parms[oper_dir].sel_spec,vtfm_bgt[47]);
		cur_dir_parms[oper_dir].dir_cpos=0;
		restore_cursor=0;
	}

	read_dir(oper_dir);

	if (err_sw)
		dup_dir_cont(oper_dir);
	else
	{
		if (restore_cursor &&
			rest_cur_dir_cont[oper_dir].file_type >= 0)
			find_dir_cpos(oper_dir,
				rest_cur_dir_cont[oper_dir].file_spec);

		alt_dir=(oper_dir+1)%2;

		strcpy(dir_name,cur_dir_parms[oper_dir].dir_spec);
		strcpy(dname,cur_dir_parms[alt_dir].dir_spec);
		dspec_toupper(dir_name);
		dspec_toupper(dname);

		if (fspec_compare(dir_name,dname) == 0)
		{
			strcpy(dir_name,cur_dir_parms[oper_dir].find_spec);
			strcpy(dname,cur_dir_parms[alt_dir].find_spec);
			fspec_toupper(dir_name);
			fspec_toupper(dname);

			if (fspec_compare(dir_name,dname) == 0)
						dup_dir_cont(oper_dir);
			else
				read_dir(alt_dir);
		}
		else
			read_dir(alt_dir);

		if (rest_cur_dir_cont[alt_dir].file_type >= 0)
			find_dir_cpos(alt_dir,
				rest_cur_dir_cont[alt_dir].file_spec);
	}
}

void save_envir()
{
	char	mark[]={"VTfm"};

	int	bdate=0x17071952,
		err_sw=1;

	FILE	*cfg_file;

	remove(VFM_ENV_FILE ";*");

	cfg_file=fopen(VFM_ENV_FILE,"wb");

	if (cfg_file &&
		fwrite(mark,4,1,cfg_file) &&
		fwrite(&bdate,4,1,cfg_file) &&
		fwrite(&pan_orient,4,1,cfg_file) &&
		fwrite(&oper_dir,4,1,cfg_file) &&
		fwrite(&fsm_unit,4,1,cfg_file) &&
		fwrite(&cur_dir_parms[0],
			sizeof(struct tag_dir_parms),1,cfg_file) &&
		fwrite(cur_dir_cont[0][cur_dir_parms[0].dir_cpos],
			sizeof(struct tag_dir_cont),1,cfg_file) &&
		fwrite(&cur_dir_parms[1],
			sizeof(struct tag_dir_parms),1,cfg_file) &&
		fwrite(cur_dir_cont[1][cur_dir_parms[1].dir_cpos],
			sizeof(struct tag_dir_cont),1,cfg_file) &&
		fwrite(&full_panel,4,1,cfg_file))
	{
		fclose(cfg_file);
		err_sw=0;
	}
	else
		if (cfg_file)
			fclose(cfg_file);

	if (err_sw)
		printf("Error writing file %s\n",VFM_ENV_FILE);
}
