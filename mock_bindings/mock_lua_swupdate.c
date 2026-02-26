/*
 * (C) Copyright 2026 Siemens AG
 * Konrad Schwarz <konrad.schwarz@siemens.com>
 *
 * SPDX-License-Identifier:     LGPL-2.1-or-later
 */

# include       <network_ipc.h>
# include       <progress_ipc.h>
# include       <stdlib.h>

# pragma GCC diagnostic ignored "-Wunused-parameter"

# if    0 /* uncritical */
void
swupdate_prepare_req(struct swupdate_request *const req)
{
}
# endif
 
# define        PROGRESS_IPC_CONTROL_CONFD      4712

int
ipc_inst_start_ext(void *const priv, ssize_t const size)
{
        return PROGRESS_IPC_CONTROL_CONFD;
}

static struct ipc_test_msg {
        size_t size;
        char const *buf;
} const ipc_test_msgs [] = {

# define        IPC_MSG_INIT(MSG)\
        { sizeof MSG - sizeof "", MSG },

# include       "ipc_test_data.h"

# undef        IPC_MSG_INIT
}, *ipc_test = ipc_test_msgs;

int
ipc_send_data(int const connfd, char *const buf, int const size)
{
        if (PROGRESS_IPC_CONTROL_CONFD != connfd)
                abort ();
        if (ipc_test_msgs + IPC_SENT_MSG <= ipc_test)
                abort ();
        if (ipc_test->size != size)
                abort ();
        if (memcmp (buf, ipc_test->buf, size))
                abort ();
        ++ipc_test;
        return size;
}

void
ipc_end (int const connfd)
{
        if (PROGRESS_IPC_CONTROL_CONFD != connfd)
                abort ();
}

int
ipc_wait_for_complete (getstatus const callback)
{
        ipc_message msg;
	msg.data.status.error = 0;
        msg.data.status.current = DONE;
        if (ipc_test_msgs + IPC_SENT_MSG > ipc_test
                        || 1 [&ipc_test_msgs] <= ipc_test)
                abort ();
        strncpy (msg.data.status.desc, ipc_test->buf,
                        sizeof msg.data.status.desc);
        ++ipc_test;
        callback (&msg);
        return IDLE;
}

int
ipc_postupdate (ipc_message *const msg)
{
        msg->type = ACK;
        return 0;
}

# define        PROGRESS_IPC_CONFD      4711

int
progress_ipc_connect (bool const reconnect)
{
        return PROGRESS_IPC_CONFD;
}

# if    0
typedef enum {
	IDLE,
	START,
	RUN,
	SUCCESS,
	FAILURE,
	DOWNLOAD,
	DONE,
	SUBPROCESS,
	PROGRESS,
} RECOVERY_STATUS;

typedef enum {
	SOURCE_UNKNOWN,
	SOURCE_WEBSERVER,
	SOURCE_SURICATTA,
	SOURCE_DOWNLOADER,
	SOURCE_LOCAL,
	SOURCE_CHUNKS_DOWNLOADER
} sourcetype;

#define PRINFOSIZE	(1 << 11)

struct progress_msg {
	uint32_t	apiversion;	/* API Version for compatibility check */
	uint32_t	status;		/* Update Status (Running, Failure) */
	uint32_t	dwl_percent;	/* % downloaded data */
	unsigned long long dwl_bytes;   /* total of bytes to be downloaded */
	uint32_t	nsteps;		/* No. total of steps */
	uint32_t	cur_step;	/* Current step index */
	uint32_t	cur_percent;	/* % in current step */
	char		cur_image[256];	/* Name of image to be installed */
	char		hnd_name[64];	/* Name of running handler */
	uint32_t	source;		/* Interface that triggered the update */
	uint32_t 	infolen;    	/* Len of data valid in info */
	char		info[PRINFOSIZE]; /* additional information about install */
} __attribute__ ((__packed__));
# endif

int
progress_ipc_receive (int *const connfd, struct progress_msg *const msg)
{
        static struct progress_msg const progress_msg [] = {
# define        PROGRESS_MSG_INIT(\
                        STATUS,\
                        DWL_PERCENT,\
                        DWL_BYTES,\
                        NSTEPS,\
                        CUR_STEP,\
                        CUR_PERCENT,\
                        CUR_IMAGE,\
                        HND_NAME,\
                        SOURCE,\
                        INFO\
                        )\
                {\
                        API_VERSION,\
                        STATUS,\
                        DWL_PERCENT,\
                        DWL_BYTES,\
                        NSTEPS,\
                        CUR_STEP,\
                        CUR_PERCENT,\
                        CUR_IMAGE,\
                        HND_NAME,\
                        SOURCE_ ## SOURCE,\
                        sizeof (INFO) - sizeof "", INFO\
                },

# include       "test_data.h"

        };

        static struct progress_msg const *cur_msg = progress_msg;

        if (PROGRESS_IPC_CONFD != *connfd)
                abort ();

        if (1 [&progress_msg] <= cur_msg)
                return 0;

        *msg = *cur_msg++;
        return 1;
}
