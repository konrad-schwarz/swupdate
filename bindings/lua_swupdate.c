/*
 * (C) Copyright 2018
 * Stefano Babic, stefano.babic@swupdate.org.
 *
 * SPDX-License-Identifier:	LGPL-2.1-or-later
 */

#include <progress_ipc.h>
#include <lua.h>
#include <lauxlib.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/select.h>
#include <network_ipc.h>
#include <stdlib.h>

#include "auxiliar.h"
#include "lua_compat.h"

# if 503 > LUA_VERSION_NUM
#	define	PR_LUA_RAWGET(L, index)\
		(lua_rawget (L, index), lua_type (L, -1))
# else
#	define	PR_LUA_RAWGET(L, index)\
		lua_rawget (L, index)
# endif

# if	0	/* GCC still can't modify diagnostics within expressions,
		only between statements, unfortunately */
#	define	GCC_DIAGNOSTIC(KIND, OPTION)\
	GCC_DIAGNOSTIC_(GCC diagnostic KIND #OPTION)
#	define	GCC_DIAGNOSTIC_(DIAGNOSTIC)\
	_Pragma (# DIAGNOSTIC)

#	define	GCC_DIAGNOSTIC_PUSH\
	_Pragma ("GCC diagnostic push")
#	define	GCC_DIAGNOSTIC_POP\
	_Pragma ("GCC diagnostic pop")

	/* work around the non-const-qualification of argument p */
#	define	PR_LUA_PUSHLIGHTUSERDATA(L, P)\
	GCC_DIAGNOSTIC_PUSH\
	GCC_DIAGNOSTIC (ignored, -Wunused-value)\
	(sizeof ((void (*) (lua_State *, void const *)) 0) (L, P),\
	lua_pushlightuserdata (L, (void *) P))\
	GCC_DIAGNOSTIC_POP

# else
#	define	GCC_DIAGNOSTIC(KIND, OPTION)
#	define	GCC_DIAGNOSTIC_PUSH
#	define	GCC_DIAGNOSTIC_POP
	/* work around the non-const-qualification of argument p */
#	define	PR_LUA_PUSHLIGHTUSERDATA(L, P)\
	lua_pushlightuserdata (L, (void *) P)
# endif

#define WAIT 1

#define LUA_PUSH_STRING(key, data)  do {	\
	lua_pushstring(L, key);			\
	lua_pushstring(L, data);		\
	lua_settable(L, -3);			\
} while (0)

#define LUA_PUSH_BOOL(key, data)  do {		\
	lua_pushstring(L, key);			\
	lua_pushboolean(L, data);		\
	lua_settable(L, -3);			\
} while (0)

#define LUA_PUSH_NUMBER(key, data)  do {	\
	lua_pushstring(L, key);			\
	lua_pushnumber(L, (double) data);	\
	lua_settable(L, -3);			\
} while (0)

#define LUA_PUSH_INT(key, data)  do {		\
	lua_pushstring(L, key);			\
	lua_pushinteger(L, data);		\
	lua_settable(L, -3);			\
} while (0)

static int progress(lua_State *L);
static int progress_connect(lua_State *L);
static int progress_receive(lua_State *L);
static int progress_close(lua_State *L);

static int ctrl(lua_State *L);
static int ctrl_connect(lua_State *L);
static int ctrl_write(lua_State *L);
static int ctrl_close(lua_State *L);
static int ctrl_close_socket(lua_State *L);

/*
 * Return a table with all interface and their IP address
 */
static int netif(lua_State *L)
{

	struct ifaddrs * ifAddrStruct=NULL;
	struct ifaddrs * ifa=NULL;
	void *tmpAddrPtr=NULL;

	getifaddrs(&ifAddrStruct);

	lua_newtable(L);

	for (ifa = ifAddrStruct; ifa != NULL; ifa = ifa->ifa_next) {
		if (!ifa->ifa_addr) {
			continue;
		}
		/* Check if running */
		if ((ifa->ifa_flags & IFF_UP) == 0)
			continue;

		if ((ifa->ifa_flags & IFF_LOOPBACK) != 0)
			continue;

		if (ifa->ifa_addr->sa_family == AF_INET) { // Should be IPv4
			char addressBuffer[INET_ADDRSTRLEN];
			char netmaskBuffer[INET_ADDRSTRLEN];
			char buf[2 * INET_ADDRSTRLEN];
			tmpAddrPtr=&((struct sockaddr_in *)ifa->ifa_addr)->sin_addr;
			inet_ntop(AF_INET, tmpAddrPtr, addressBuffer, INET_ADDRSTRLEN);
			tmpAddrPtr=&((struct sockaddr_in *)ifa->ifa_netmask)->sin_addr;
			inet_ntop(AF_INET, tmpAddrPtr, netmaskBuffer, INET_ADDRSTRLEN);
			snprintf(buf, sizeof(buf), "%s %s", addressBuffer, netmaskBuffer);
			LUA_PUSH_STRING(ifa->ifa_name, buf);
		}
	}

	if (ifAddrStruct!=NULL) freeifaddrs(ifAddrStruct);

	return 1;
}

struct ctrl_obj {
	int socket;
};

/* control object methods */
static luaL_Reg ctrl_methods[] = {
	{"__gc",       ctrl_close_socket},
	{"__tostring", auxiliar_tostring},
	{"connect",    ctrl_connect},
	{"write",      ctrl_write},
	{"close",      ctrl_close},
	{NULL,	       NULL}
};

/**
 * @brief Connect to SWUpdate control socket.
 *
 * @param  [Lua] The swupdate_control class instance.
 * @return [Lua] The connection handle (mostly for information), or,
 *		 in case of errors, nil plus an error message.
 */
static int ctrl_connect(lua_State *L) {
	struct ctrl_obj *p = (struct ctrl_obj *) auxiliar_checkclass(L, "swupdate_control", 1);
	struct swupdate_request req;
	if (p->socket != -1) {
		lua_pop(L, 1);
		lua_pushnil(L);
		lua_pushstring(L, "Already connected to SWUpdate control socket.");
		return 2;
	}

	swupdate_prepare_req(&req);
	req.source = SOURCE_LOCAL;
	int connfd = ipc_inst_start_ext(&req, sizeof(req));
	if (connfd < 0) {
		lua_pop(L, 1);
		lua_pushnil(L);
		lua_pushstring(L, "Cannot connect to SWUpdate control socket.");
		return 2;
	}

	p->socket = connfd;

	lua_pop(L, 1);
	lua_pushnumber(L, connfd);
	lua_pushnil(L);

	return 2;
}

/**
 * @brief Write data chunk to SWUpdate's control socket.
 *
 * @param  [Lua] The swupdate_control class instance.
 * @param  [Lua] Lua String chunk data to write to SWUpdate's control socket.
 * @return [Lua] True, or, in case of errors, nil plus an error message.
 */
static int ctrl_write(lua_State *L) {
	struct ctrl_obj *p = (struct ctrl_obj *) auxiliar_checkclass(L, "swupdate_control", 1);
	luaL_checktype(L, 2, LUA_TSTRING);

	if (p->socket == -1) {
		lua_pushnil(L);
		lua_pushstring(L, "Not connected to SWUpdate control socket.");
		goto ctrl_write_exit;
	}

	size_t len = 0;
	const char* buf = lua_tolstring(L, 2, &len);
	if (!buf) {
		lua_pushnil(L);
		lua_pushstring(L, "Error converting Lua chunk data.");
		goto ctrl_write_exit;
	}
	if (ipc_send_data(p->socket, (char *)buf, len) < 0) {
		lua_pushnil(L);
		lua_pushstring(L, "Error writing to SWUpdate control socket.");
		goto ctrl_write_exit;
	}

	lua_pushboolean(L, true);
	lua_pushnil(L);

ctrl_write_exit:
	lua_remove(L, 1);
	lua_remove(L, 1);
	return 2;
}

static int ctrl_close_socket(lua_State *L) {
	struct ctrl_obj *p = (struct ctrl_obj *) auxiliar_checkclass(L, "swupdate_control", 1);
	(void)ipc_end(p->socket);
	p->socket = -1;
	lua_remove(L, 1);
	return 0;
}

static char *ipc_wait_error_msg = NULL;
static int ipc_wait_get_msg(ipc_message *msg)
{
	if (msg->data.status.error != 0 && msg->data.status.current == FAILURE) {
		free(ipc_wait_error_msg);
		ipc_wait_error_msg = strdup(msg->data.status.desc);
	}
	return 0;
}

/**
 * @brief Close connection to SWUpdate control socket.
 *
 * @param  [Lua] The swupdate_control class instance.
 * @return [Lua] True, or, in case of errors, nil plus an error message.
 */
static int ctrl_close(lua_State *L) {
	struct ctrl_obj *p = (struct ctrl_obj *) auxiliar_checkclass(L, "swupdate_control", 1);
	if (p->socket == -1) {
		lua_pop(L, 1);
		lua_pushboolean(L, true);
		lua_pushnil(L);
		return 2;
	}

	(void)ctrl_close_socket(L);

	if ((RECOVERY_STATUS)ipc_wait_for_complete(ipc_wait_get_msg) == FAILURE) {
		lua_pushnil(L);
		lua_pushstring(L, ipc_wait_error_msg);
		free(ipc_wait_error_msg);
		ipc_wait_error_msg = NULL;
		return 2;
	}

	ipc_message msg;
	msg.data.procmsg.len = 0;
	if (ipc_postupdate(&msg) != 0 || msg.type != ACK) {
		lua_pushnil(L);
		lua_pushstring(L, "SWUpdate succeeded but post-update action failed.");
		return 2;
	}

	lua_pushboolean(L, true);
	lua_pushnil(L);
	return 2;
}

static int ctrl(lua_State *L) {
	/* allocate control object */
	struct ctrl_obj *p = (struct ctrl_obj *) lua_newuserdata(L, sizeof(*p));
	p->socket = -1;

	/* set its type as master object */
	auxiliar_setclass(L, "swupdate_control", -1);

	return 1;
}

struct prog_obj {
	RECOVERY_STATUS	status;
	int	socket;
	struct	progress_msg msg;
};

/* progress object methods */
static luaL_Reg progress_methods[] = {
    {"__gc",		progress_close},
    {"__tostring",	auxiliar_tostring},
    {"close",		progress_close},
    {"connect",		progress_connect},
    {"receive",		progress_receive},
    {}
};

/**
 * @brief Connect to SWUpdate progress socket.
 *
 * @param  [Lua] The swupdate_progress class instance.
   @return [Lua] The connection handle (mostly for information), or,
 *		 in case of errors, nil plus an error message.
 */
static int progress_connect(lua_State *L) {
	struct prog_obj *p = (struct prog_obj *) auxiliar_checkclass(L, "swupdate_progress", 1);
	int connfd;

	close(p->socket);
	connfd = progress_ipc_connect(WAIT);
	if (connfd < 0) {
		lua_pop(L, 1);
		lua_pushnil(L);
		lua_pushstring(L, "Cannot connect to SWUpdate progress socket.");
		return 2;
	}
	p->socket = connfd;
	p->status = IDLE;

	lua_pop(L, 1);
	lua_pushnumber(L, connfd);
	lua_pushnil(L);

	return 2;
}

static int progress_close(lua_State __attribute__ ((__unused__)) *L) {
	return 1;
}

static void
progress_get_label (lua_State *const L, char const *const field_key)
{
	int type;

	/* */
	PR_LUA_PUSHLIGHTUSERDATA (L, field_key);
	/* luf */
	if (LUA_TSTRING != (type = PR_LUA_RAWGET (L, LUA_REGISTRYINDEX)))
		luaL_error (L, "Expecting a string, got a %s",
				lua_typename (L, type));
	/* fs */
}

static char const recovery_status [] = "RECOVERY_STATUS",
	source_type [] = "sourcetype";

static void
progress_set_label (lua_State *const L,
		char const *const field_key,
		char const *const label_table,
		lua_Integer const label)
{
	int type;
	/* pt */
	progress_get_label (L, field_key);
	/* pt fs */
	PR_LUA_PUSHLIGHTUSERDATA (L, label_table);
	/* pt fs lu */
	if (LUA_TTABLE != (type = PR_LUA_RAWGET (L, LUA_REGISTRYINDEX)))
		luaL_error (L, "Expecting a table, got a %s",
				lua_typename (L, type));
	/* pt fs t */
	lua_rawgeti (L, -1, label); /* should be a string, but maybe someone
				       changed this, or a new label
				       was added without this code
				       being updated -- so no type check */
	/* pt fs t s */
	lua_remove (L, -2);
	/* pt fs s */
	lua_rawset (L, -3);
	/* pt */
}


static void
progress_set_integer (lua_State *const L,
		char const *const field_key,
		lua_Integer const value)
{
	/* pt */
	progress_get_label (L, field_key);
	/* pt fs */
	lua_pushinteger (L, value);
	/* pt fs i */
	lua_rawset (L, -3);
	/* pt */
}

static void
progress_set_string (lua_State *const L,
		char const *const field_key,
		char const *const value)
{
	/* pt */
	progress_get_label (L, field_key);
	/* pt fs */
	lua_pushstring (L, value);
	/* pt fs s */
	lua_rawset (L, -3);
	/* pt */
}

static void
progress_set_lstring (lua_State *const L,
		char const *const field_key,
		char const *const value,
		size_t const len)
{
	/* pt */
	progress_get_label (L, field_key);
	/* pt fs */
	lua_pushlstring (L, value, len);
	/* pt fs s */
	lua_rawset (L, -3);
	/* pt */
}

# define ALL_PROGRESS_LABELS(MACRO)\
	MACRO (apiversion)\
	MACRO (status)\
	MACRO (download)\
	MACRO (source)\
	MACRO (nsteps)\
	MACRO (step)\
	MACRO (percent)\
	MACRO (artifact)\
	MACRO (handler)\
	MACRO (info)\
	MACRO (status_label)\
	MACRO (source_label)\

enum progress_field_enum {

# define PROGRESS_FIELD_ENUM(LABEL)\
	progress_field_ ## LABEL,

	ALL_PROGRESS_LABELS (PROGRESS_FIELD_ENUM)

# undef PROGRESS_FIELD_ENUM

	progress_field_enum_last

};

static struct progress_field {
	char const *name;
	size_t len;
} const progress_field [] = {

# define PROGRESS_FIELD_STRING(LABEL)\
	{ #LABEL, sizeof #LABEL - sizeof "" },

	ALL_PROGRESS_LABELS (PROGRESS_FIELD_STRING)

# undef PROGRESS_FIELD_STRING
};


static int
progress_receive(lua_State *const L)
{
	struct prog_obj *p = (struct prog_obj *) auxiliar_checkclass(L, "swupdate_progress", 1);
	int connfd = p->socket;
	if (progress_ipc_receive(&connfd, &p->msg) <= 0) {
		lua_pushnil(L);
		return 1;
	};
	lua_newtable(L);

	/* pt */

# define	PROGRESS_SET_INTEGER(FIELD, MSG_FIELD)\
	do {\
		progress_set_integer (L,\
			progress_field [progress_field_ ## FIELD].name,\
			p->msg.MSG_FIELD);\
	} while (0)

# define	PROGRESS_SET_STRING(FIELD, MSG_FIELD)\
	do {\
		progress_set_string (L,\
			progress_field [progress_field_ ## FIELD].name,\
			p->msg.MSG_FIELD);\
	} while (0)

# define	PROGRESS_SET_LSTRING(FIELD, MSG_FIELD, LEN)\
	do {\
		progress_set_lstring (L,\
			progress_field [progress_field_ ## FIELD].name,\
			p->msg.MSG_FIELD, LEN);\
	} while (0)

# define	PROGRESS_SET_LABEL(FIELD, LABEL_TABLE, MSG_FIELD)\
	do {\
		progress_set_label (L,\
			progress_field\
			[progress_field_ ## FIELD ## _label].name,\
			LABEL_TABLE,\
			p->msg.MSG_FIELD);\
	} while (0)

	PROGRESS_SET_INTEGER (apiversion, apiversion);
	PROGRESS_SET_INTEGER (status, status);
	PROGRESS_SET_INTEGER (download, dwl_percent);
	PROGRESS_SET_INTEGER (source, source);
	PROGRESS_SET_INTEGER (nsteps, nsteps);
	PROGRESS_SET_INTEGER (step, cur_step);
	PROGRESS_SET_INTEGER (percent, cur_percent);
	PROGRESS_SET_STRING (artifact, cur_image);
	PROGRESS_SET_STRING (handler, hnd_name);
	if (p->msg.infolen)
		PROGRESS_SET_LSTRING (info, info, p->msg.infolen);

	PROGRESS_SET_LABEL (status, recovery_status, status);
	PROGRESS_SET_LABEL (source, source_type, source);

# undef	PROGRESS_SET_LABEL
# undef	PROGRESS_SET_STRING
# undef	PROGRESS_SET_INTEGER

	/* pt */

	p->status = p->msg.status;

	return 1;
}

static int progress(lua_State *L) {
	/* allocate progress object */
	struct prog_obj *p = (struct prog_obj *) lua_newuserdata(L, sizeof(*p));
	p->socket = -1;
	p->status = IDLE;

	/* set its type as master object */
	auxiliar_setclass(L, "swupdate_progress", -1);

	return 1;
}

static const luaL_Reg lua_swupdate[] = {
  {"progress", progress},
  {"control", ctrl},
  {"ipv4", netif},
  {}
};

/*
 * Initialization of C module
 */

struct label_init {
	int cardinal;
	char const *label;
	size_t label_len;
};

# define LABEL_INIT(X)\
	{ X, #X, sizeof #X - sizeof "" },


static void
process_labels (lua_State *const L,
		char const *const table_name,
		size_t const table_name_len,
		struct label_init const *li,
		struct label_init const *const li_end)
{
	/* mt */
# if	0
	char const *const table_lua =
# endif
	lua_pushlstring (L, table_name, table_name_len);
	/* mt tn */
	lua_newtable (L);
	/* mt tn t */
	PR_LUA_PUSHLIGHTUSERDATA (L, table_name);
	/* mt tn t lu */
	lua_pushvalue (L, -2);
	/* mt tn t lu t */
	lua_settable (L, LUA_REGISTRYINDEX);
	/* mt tn t */
	for (; li_end > li; ++li) {
		/* mt tn t */
# if	0
		char const *const label_lua =
# endif
		lua_pushlstring (L, li->label, li->label_len);
		/* mt tn t s */
		lua_pushinteger (L, li->cardinal);
		/* mt tn t s i */
		lua_pushvalue (L, -2);
		/* mt tn t s i s */
		lua_rawseti (L, -4, li->cardinal);
		/* mt tn t s i */
		lua_rawset (L, -3);
		/* mt tn t */
	}
	/* mt tn t */
	lua_rawset (L, -3);
	/* mt */
}

# pragma GCC diagnostic ignored "-Wmissing-prototypes"
int
luaopen_lua_swupdate(lua_State *L)
{
	luaL_newlib(L, lua_swupdate);
	/* mt */
	/* Export the RECOVERY_STATUS enum */
	static struct label_init const recovery_labels [] = {
		LABEL_INIT (IDLE)
		LABEL_INIT (START)
		LABEL_INIT (RUN)
		LABEL_INIT (SUCCESS)
		LABEL_INIT (FAILURE)
		LABEL_INIT (DOWNLOAD)
		LABEL_INIT (DONE)
		LABEL_INIT (SUBPROCESS)
		LABEL_INIT (PROGRESS)
	};
	process_labels (L, recovery_status, sizeof recovery_status - sizeof "",
			recovery_labels, 1 [&recovery_labels]);
	/* mt */
	/* Export the sourcetype enum */
	static struct label_init const source_labels [] = {

# define	SOURCE_LABEL_INIT(S)\
		LABEL_INIT (SOURCE_ ## S)

		SOURCE_LABEL_INIT (UNKNOWN)
		SOURCE_LABEL_INIT (WEBSERVER)
		SOURCE_LABEL_INIT (SURICATTA)
		SOURCE_LABEL_INIT (DOWNLOADER)
		SOURCE_LABEL_INIT (LOCAL)
		SOURCE_LABEL_INIT (CHUNKS_DOWNLOADER)
	};
	process_labels (L, source_type, sizeof source_type - sizeof "",
			source_labels, 1 [&source_labels]);
	/* mt */

	struct progress_field const *f;
	for (f = progress_field; 1 [&progress_field] > f; ++f) {
		/* mt */
		PR_LUA_PUSHLIGHTUSERDATA (L, f->name);
		/* mt luf */
		lua_pushlstring (L, f->name, f->len);
		/* mt luf s */
		lua_rawset (L, LUA_REGISTRYINDEX);
		/* mt */
	}

	/* mt */

	auxiliar_newclass(L, "swupdate_progress", progress_methods);
	auxiliar_newclass(L, "swupdate_control", ctrl_methods);
	return 1;
}
