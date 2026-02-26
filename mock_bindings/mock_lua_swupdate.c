# include       <progress_ipc.h>
# include       <stdlib.h>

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
