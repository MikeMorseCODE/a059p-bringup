# Copyright, Linaro Ltd, 2023
# SPDX-License-Identifier: BSD-3-Clause
dnl From audioreach-topology's module_vol_ctrl.m4, without the "MultiMediaN Playback Volume" control:
dnl the kernel sets the gain once (SPKPROT_ADSP_GAIN) and refuses a graph where a control exists.
include(`util/util.m4') dnl
dnl AR_MODULE_VOL_FIXED(index, sgidx, container-idx, iid,  maxip-ports, max-op-ports, src-port, dst-port, dist-iid
define(`AR_MODULE_VOL_FIXED',
`SectionVendorTuples."NAME_PREFIX.vol_ctrl$1_tuples" {'
`        tokens "audioreach_tokens"'
`'
`        tuples."word.u32_data" {'
`                AR_TKN_U32_MODULE_INSTANCE_ID STR($4)'
`                AR_TKN_U32_MODULE_ID STR(MODULE_ID_VOL_CTRL)'
`                AR_TKN_U32_MODULE_MAX_IP_PORTS STR($5)'
`                AR_TKN_U32_MODULE_MAX_OP_PORTS STR($6)'
`                AR_TKN_U32_MODULE_SRC_OP_PORT_ID STR($7)'
`                AR_TKN_U32_MODULE_DST_IN_PORT_ID STR($8)'
`                AR_TKN_U32_MODULE_SRC_INSTANCE_ID STR($4)'
`                AR_TKN_U32_MODULE_DST_INSTANCE_ID STR($9)'
`        }'
`}'
`'
`SectionData."NAME_PREFIX.vol_ctrl$1_data" {'
`        tuples "NAME_PREFIX.vol_ctrl$1_tuples"'
`}'
`'
`SectionWidget."NAME_PREFIX.vol_ctrl$1" {'
`        index STR($1)'
`        type "pga"'
`        no_pm "true"'
`        event_type "1"'
`        event_flags "15"'
`        subseq "10"'
`        data ['
`                "NAME_PREFIX.sub_graph$2_data"'
`                "NAME_PREFIX.container$3_data"'
`                "NAME_PREFIX.vol_ctrl$1_data"'
`        ]'
`}') dnl
