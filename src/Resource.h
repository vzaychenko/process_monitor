#pragma once

// String resources
#define IDS_APP_TITLE        100
#define IDS_BTN_END          101
#define IDS_MENU_END         102
#define IDS_MENU_REFRESH     103
#define IDS_MSG_SELECT_FIRST 104
#define IDS_MSG_CONFIRM_KILL 105
#define IDS_MSG_KILL_OK      106
#define IDS_MSG_KILL_FAIL    107
#define IDS_MSG_ENUM_ERROR   108

// Menus
#define IDR_CONTEXTMENU 200
#define IDM_END_PROCESS 201
#define IDM_REFRESH_NOW 202

// Controls
#define IDC_MAIN_LISTVIEW 300
#define IDC_BTN_END       301
#define IDC_MEMGRAPH      302

// Icon
#define IDI_MAIN_ICON 400

// App-defined messages
#define WM_APP_UPDATE_PROCESS (WM_APP + 1)
#define WM_APP_UPDATE_MEMORY  (WM_APP + 2)

// ListView columns
#define COL_PID       0
#define COL_NAME      1
#define COL_PATH      2
#define COL_MEMORY    3
#define COL_THREADS   4
#define COL_STARTTIME 5
#define COL_COUNT     6