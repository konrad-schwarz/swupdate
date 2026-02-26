# define        API_VERSION     4713

        PROGRESS_MSG_INIT (
                        START /* STATUS */,
                        0 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        0 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 1" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        DOWNLOAD /* STATUS */,
                        0 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        0 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 2" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        DOWNLOAD /* STATUS */,
                        50 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        0 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        DOWNLOAD /* STATUS */,
                        100 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        0 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 4" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        PROGRESS /* STATUS */,
                        100 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        0 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        PROGRESS /* STATUS */,
                        100 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        50 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "another message" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        PROGRESS /* STATUS */,
                        100 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        100 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 5" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        PROGRESS /* STATUS */,
                        100 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        100 /* CUR_STEP */,
                        100 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 6" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        PROGRESS /* STATUS */,
                        100 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        100 /* CUR_STEP */,
                        50 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 7" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        SUCCESS /* STATUS */,
                        100 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        100 /* CUR_STEP */,
                        50 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 8" /* INFO */
                        )

        PROGRESS_MSG_INIT (
                        IDLE /* STATUS */,
                        0 /* DWL_PERCENT */,
                        1 << 30 /* DWL_BYTES */,
                        100 /* NSTEPS */,
                        1 /* CUR_STEP */,
                        0 /* CUR_PERCENT */,
                        "vmlinuz" /* CUR_IMAGE */,
                        "round-robin" /* HND_NAME */,
                        SURICATTA /* SOURCE */,
                        "msg 9" /* INFO */
                        )
