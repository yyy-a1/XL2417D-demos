########################################################################################
#
# @file scutils.py
#
# @brief Utility library for all SConscripts
#
# Copyright (C) RivieraWaves 2009-2015
#
#########################################################################################

import sys
import os
import os.path
from os.path import join
import datetime
import subprocess

#-----------------------------------------------------------
# Scons include + utility function
#-----------------------------------------------------------

from SCons.Script import *


def ext_path(scons_path):
    """Convert an absolute SCons path (with eventual #)
       to an normal path for external tools"""

    if scons_path[0] == '#':
        if len(scons_path) > 1 and scons_path[1] == '/':
            scons_path = scons_path[2:]
        else:
            scons_path = scons_path[1:]

        print(scons_path)
        scons_path = join(Dir('#').abspath, scons_path)
    return os.path.normpath(scons_path)


def diff_path(path_base, path_ext):
    """Get the relative path from path_ext to path_base.
       work only if ext is included in base"""

    diff = ''
    path_base = os.path.abspath(ext_path(path_base))
    path_ext = os.path.abspath(ext_path(path_ext))

    while path_base != path_ext:
        path_ext, path_last = os.path.split(path_ext)
        if not path_last: raise  # not included!
        diff = join(path_last, diff)

    return os.path.normpath(diff)

# def cyg2win(path):
#    if path[:10] == '/cygdrive/':
#        path = path[10] + ':' + path[11:]
#    elif path[0] == '/':
#        print "ERROR ", path
#    else:
#        print "relative ", path
#    return path.replace('/','\\')


#-----------------------------------------------------------
# Local includes
#-----------------------------------------------------------
sys.path.append(ext_path('#/../tools/parsec'))


def rvds_find():
    rvds = 'rvds41'
    try:
        rvds_path = os.environ['ARMCC41BIN']
    except KeyError:
        rvds = 'rvds31'
        try:
            rvds_path = os.environ['RVCT31BIN']
        except KeyError:
            print "Neither RVDS 3.1 nor 4.1 is installed on this computer"
            raise
    # First search in the SCons path and then the OS path:
    return rvds


def env_init(env):
    """
    #-----------------------------------------------------------
    # Default initialization for environments
    #-----------------------------------------------------------
    """

    # optimization level (1 to 6 or s supported)
    env['OPTIM'] = ARGUMENTS.get('O'      , '1')

    # Static definitions of functions, variables and constant
    env['STATIC'] = ARGUMENTS.get('STATIC', 'on')

    # Board Display
    env['DISPLAY'] = ARGUMENTS.get('DISPLAY', 'on' if (ARGUMENTS.get('PLF', 'bluegrip') in ['ricow', 'bluegrip'] and
                                                            ARGUMENTS.get('PRODUCT', 'ble-splitemb') != 'rom') else 'off')

   # Board GPIOs
    env['GPIO'] = ARGUMENTS.get('GPIO', 'on' if (ARGUMENTS.get('PLF', 'ricow') in ['ricow', 'bluegrip'] and
                                                        ARGUMENTS.get('PRODUCT', 'btdm') != "rom") else 'off')

    # role (broadcaster, observer, peripheral, central or all)
    env['ROLE'] = ARGUMENTS.get('ROLE'   , 'all')
    # Number of supported LE activities (scan, connection, advertising, initiating)
    env['ACT'] = ARGUMENTS.get('ACT'    , '12')
    # number of supported LE connections (relevant only for Host stack, when central or peripheral)
    env['CON'] = ARGUMENTS.get('CON'    , '10')
    # number of supported ACL connections
    env['ACL'] = ARGUMENTS.get('ACL'    , '7')
    # number of supported SCO connections
    env['SCO'] = ARGUMENTS.get('SCO'    , '2')
    # Connection-less Slave Broadcast (on or off)
    env['CSB'] = ARGUMENTS.get('CSB'    , 'off')
    # Piconet Clock Adjust (on or off)
    env['PCA'] = ARGUMENTS.get('PCA'    , 'on')
    # Voice Over HCI (on or off)
    env['VOHCI'] = ARGUMENTS.get('VOHCI'  , 'on')
    # Non Volatile Data Storage
    env['NVDS'] = ARGUMENTS.get('NVDS'   , 'on')
    # HCI Transport Layer (forced by default in splitted configurations)
    env['HCITL'] = ARGUMENTS.get('HCITL'   , 'off')
    # RF used (ripple, atlas, extrc)
    env['RF'] = ARGUMENTS.get('RF'     , 'ripple' if ARGUMENTS.get('PLF', 'ricow') != 'refip' else 'extrc')
    # Modem Bypass
    env['MBP'] = ARGUMENTS.get('MBP'    , 'off')
    # Audio Sync
    env['AUSY'] = ARGUMENTS.get('AUSY'   , 'off')
    # maximum number of devices in RAL
    env['RAL'] = ARGUMENTS.get('RAL' , '3')

    ###################################################
    # BLE Host Specifics
    ###################################################
    # Application Host Interface Transport Layer
    env['AHITL'] = ARGUMENTS.get('AHITL'    , 'on')
    # BLE Profiles Configuration
    # Attribute client
    env['GATT_CLI'] = ARGUMENTS.get('GATT_CLI', 'on')
    # Message API present - Only impact L2CAP and GATT tasks
    env['HL_MSG_API'] = ARGUMENTS.get('HL_MSG_API', 'on')
    # Maximum LE MTU supported for packet transmission or reception
    env['MAX_LE_MTU'] = ARGUMENTS.get('MAX_LE_MTU', '2048')
    # Maximum Attribute value supported
    env['ATT_VAL_MAX'] = ARGUMENTS.get('ATT_VAL_MAX', '2048')
    # Number of L2CAP COC channel that can be created per connection
    env['L2CAP_COC_CHAN_PER_CON_NB'] = ARGUMENTS.get('L2CAP_COC_CHAN_PER_CON_NB', '10')
    # Total Number of L2CAP channels (and GATT Bearers) that can be created in Environment heap
    env['L2CAP_CHAN_IN_ENV_NB'] = ARGUMENTS.get('L2CAP_CHAN_IN_ENV_NB', '20')

    ###################################################
    # BLE Secure Connection specifics
    ###################################################
    # Secure connection configuration (16 or 32 bits computation method)
    env['SEC_CON'] = ARGUMENTS.get('SEC_CON' , '32')  # 32 bits per default
    # Cryptographic functions unit tests
    env['CRYPTO_UT'] = ARGUMENTS.get('CRYPTO_UT' , 'off')

    ###################################################
    # Debug / Analysis Configuration
    ###################################################
    # debug mode (on or off)
    env['DBG'] = ARGUMENTS.get('DBG'    , 'on')
    # SW Profiling
    env['PROFILING'] = ARGUMENTS.get('PROFILING'    , 'off')
    # SW Memory protection feature used to detect illegal memory access
    env['MEM_PROTECTION'] = ARGUMENTS.get('MEM_PROTECTION', 'off')
    # static analysis tool (all, cppcheck, flawfinder, off)
    env['ANALYSIS'] = ARGUMENTS.get('ANALYSIS', 'off')
    # cppcheck check all configuration (on, off)
    env['CPPCHECK_ALL_CFG'] = ARGUMENTS.get('CPPCHECK_ALL_CFG', 'off')
    # cppcheck checks MISRA-C rules
    env['CPPCHECK_MISRA'] = ARGUMENTS.get('CPPCHECK_MISRA', 'off')
    # TRC used
    env['TRC'] = ARGUMENTS.get('TRC'    , 'off')
    # Build trace dictionary
    env['TRC_DICT'] = ARGUMENTS.get('TRC_DICT', 'on' if env['TRC'] != 'off' else 'off')
    # Simulation model version: all or 5.2
    env['MODEL_VER'] = ARGUMENTS.get('MODEL_VER', '5.2')

    ###################################################
    # Extended Advertising
    ###################################################

    # Aux Frame Space extension for unit test
    env['AFS_EXT'] = ARGUMENTS.get('AFS_EXT', 'off')

    ###################################################
    # Power Control
    ###################################################

    # LE Power Control
    env['LE_PWR_CTRL'] = ARGUMENTS.get('LE_PWR_CTRL', 'on')

    ###################################################
    # Direction Finding (AoA/AoD)
    ###################################################
    env['CON_CTE_REQ'] = ARGUMENTS.get('CON_CTE_REQ', 'on')
    env['CON_CTE_RSP'] = ARGUMENTS.get('CON_CTE_RSP', 'on')
    env['CONLESS_CTE_TX'] = ARGUMENTS.get('CONLESS_CTE_TX', 'on')
    env['CONLESS_CTE_RX'] = ARGUMENTS.get('CONLESS_CTE_RX', 'on')
    env['AOD'] = ARGUMENTS.get('AOD', 'on')
    env['AOA'] = ARGUMENTS.get('AOA', 'on')

    ###################################################
    # Isochronous / Audio modes configuration
    ###################################################
    # ISO Mode 0 FW support compiled - Proprietary Audio mode
    env['ISO_MODE_0'] = ARGUMENTS.get('ISO_MODE_0', 'off')
    # Use SW RSA authenthication method for ISO Mode 0
    env['ISO_MODE_0_RSA'] = ARGUMENTS.get('ISO_MODE_0_RSA', env['ISO_MODE_0'])
    # Enable Device mode in ISO Mode 0 profile
    env['ISO_MODE_0_DEVICE'] = ARGUMENTS.get('ISO_MODE_0_DEVICE', env['ISO_MODE_0'])
    # Connected Isochronous Stream FW support compiled
    env['CIS'] = ARGUMENTS.get('CIS', 'on')
    # Broadcast Isochronous Stream FW support compiled
    env['BIS'] = ARGUMENTS.get('BIS', 'on')
    # number of supported LE audio connections
    env['ISO_CON'] = ARGUMENTS.get('ISO_CON' , '3')
    # LE Audio over App/Host interface
    env['ISOOHCI'] = ARGUMENTS.get('ISOOHCI' , 'on')
    # Autonomous LE ISO Test
    env['ISOGEN'] = ARGUMENTS.get('ISOGEN' , 'on')
    # PCM Datapath for Isochronouson
    env['ISOPCM'] = ARGUMENTS.get('ISOPCM', 'on')

    # Througput test profile for debug only
    env['THPP'] = ARGUMENTS.get('THPP'    , env['ISO_MODE_0'])

    ###################################################
    # GENERIC AUDIO FRAMEWORK
    ###################################################
    # Support of Generic Audio Framework
    env["GAF"] = ARGUMENTS.get('GAF', 'off')
    # Enable all GAF features
    env["GAF_ALL_FEAT"] = ARGUMENTS.get('GAF_ALL_FEAT', env["GAF"])

    # Compile "useless" message APIs for debug purpose
    #     - CSIP MSG API present even if ATC CSIP MSG API supported
    #     - OTP MSG API present even if ACC OTP MSG API supported
    env["GAF_MSG_DBG"] = ARGUMENTS.get('GAF_MSG_DBG', 'off')
    # Compile debug functions
    env["GAF_DBG"] = ARGUMENTS.get('GAF_DBG', 'on')
    # Compile vendor specific functions
    env["GAF_VS"] = ARGUMENTS.get('GAF_VS', 'on')

    # Message API available for GAF
    env["GAF_API_MSG"] = ARGUMENTS.get('GAF_API_MSG', 'on')

    # Number of interfaces available for IAP
    env["IAP_INTF_NB"] = ARGUMENTS.get('IAP_INTF_NB', '2' if env["GAF_ALL_FEAT"] == 'on' else '0')

    # Support of Common Audio Profile Server
    env["CAPS"] = ARGUMENTS.get('CAPS', env["GAF_ALL_FEAT"])
    # Support of Common Audio Profile Client
    env["CAPC"] = ARGUMENTS.get('CAPC', env["GAF_ALL_FEAT"])

    # Support of Unicast Server role
    env["BAP_UC_SRV"] = ARGUMENTS.get('BAP_UC_SRV', env["GAF_ALL_FEAT"])
    # Support of Unicast Client role
    env["BAP_UC_CLI"] = ARGUMENTS.get('BAP_UC_CLI', env["GAF_ALL_FEAT"])
    # Support of Unicast Server role
    env["BAP_CAPA_SRV"] = ARGUMENTS.get('BAP_CAPA_SRV', env["GAF_ALL_FEAT"])
    # Support of Unicast Client role
    env["BAP_CAPA_CLI"] = ARGUMENTS.get('BAP_CAPA_CLI', env["GAF_ALL_FEAT"])
    # Support of Broadcast Source role
    env["BAP_BC_SRC"] = ARGUMENTS.get('BAP_BC_SRC', env["GAF_ALL_FEAT"])
    # Support of Broadcast Sink role
    env["BAP_BC_SINK"] = ARGUMENTS.get('BAP_BC_SINK', env["GAF_ALL_FEAT"])
    # Support of Broadcast Scan role
    env["BAP_BC_SCAN"] = ARGUMENTS.get('BAP_BC_SCAN', env["GAF_ALL_FEAT"])
    # Support of Broadcast Assistant role
    env["BAP_BC_ASSIST"] = ARGUMENTS.get('BAP_BC_ASSIST', env["GAF_ALL_FEAT"])
    # Support of Broadcast Delegator role
    env["BAP_BC_DELEG"] = ARGUMENTS.get('BAP_BC_DELEG', env["GAF_ALL_FEAT"])

    # Support of Volume Control Service Server
    env["ARC_VCS"] = ARGUMENTS.get('ARC_VCS', env["GAF_ALL_FEAT"])
    # Support of Volume Control Service Client
    env["ARC_VCC"] = ARGUMENTS.get('ARC_VCC', env["GAF_ALL_FEAT"])
    # Support of Microphone Control Service Server
    env["ARC_MICS"] = ARGUMENTS.get('ARC_MICS', env["GAF_ALL_FEAT"])
    # Support of Microphone Control Service Client
    env["ARC_MICC"] = ARGUMENTS.get('ARC_MICC', env["GAF_ALL_FEAT"])
    # Support of Audio Input Control Service Server
    env["ARC_AICS"] = ARGUMENTS.get('ARC_AICS', env["GAF_ALL_FEAT"])
    # Support of Audio Input Control Service Client
    env["ARC_AICC"] = ARGUMENTS.get('ARC_AICC', env["GAF_ALL_FEAT"])
    # Support of Volume Offset Control Service Server
    env["ARC_VOCS"] = ARGUMENTS.get('ARC_VOCS', env["GAF_ALL_FEAT"])
    # Support of Volume Offset Control Service Client
    env["ARC_VOCC"] = ARGUMENTS.get('ARC_VOCC', env["GAF_ALL_FEAT"])

    # Support of Telephone Bearer Service Server
    env["ACC_TBS"] = ARGUMENTS.get('ACC_TBS', env["GAF_ALL_FEAT"])
    # Support of Telephone Bearer Service Client
    env["ACC_TBC"] = ARGUMENTS.get('ACC_TBC', env["GAF_ALL_FEAT"])
    # Support of Media Control Service Server
    env["ACC_MCS"] = ARGUMENTS.get('ACC_MCS', env["GAF_ALL_FEAT"])
    # Support of Media Control Service Client
    env["ACC_MCC"] = ARGUMENTS.get('ACC_MCC', env["GAF_ALL_FEAT"])
    # Support of Object Transfer Service Server
    env["ACC_OTS"] = ARGUMENTS.get('ACC_OTS', env["GAF_ALL_FEAT"])
    # Support of Object Transfer Service Client
    env["ACC_OTC"] = ARGUMENTS.get('ACC_OTC', env["GAF_ALL_FEAT"])

    # Support of Coordinated Set Identification Service Set Member
    env["ATC_CSISM"] = ARGUMENTS.get('ATC_CSISM', env["GAF_ALL_FEAT"])
    # Support of Coordinated Set Identification Service Set Coordinator
    env["ATC_CSISC"] = ARGUMENTS.get('ATC_CSISC', env["GAF_ALL_FEAT"])
    # Support of Routing Active Audio Service Server
    env["ATC_RAAS"] = ARGUMENTS.get('ATC_RAAS', 'off')
    # Support of Routing Active Audio Service Client
    env["ATC_RAAC"] = ARGUMENTS.get('ATC_RAAC', 'off')

    ###################################################
    # Mesh
    ###################################################
    # Support of Mesh profile
    env['MESH'] = ARGUMENTS.get('MESH', 'off')
    # Support of Relay feature
    env['MESH_RELAY'] = ARGUMENTS.get('MESH_RELAY', 'off')
    # Support of Friend feature
    env['MESH_FRIEND'] = ARGUMENTS.get('MESH_FRIEND', 'off')
    # Support of Low Power Node feature
    env['MESH_LPN'] = ARGUMENTS.get('MESH_LPN', 'off')
    # Support of GATT Proxy feature
    env['MESH_GATT_PROXY'] = ARGUMENTS.get('MESH_GATT_PROXY', 'off')
    # Support of GATT Provisioning bearer feature
    env['MESH_GATT_PROV'] = ARGUMENTS.get('MESH_GATT_PROV', 'off')
    # Storage type ("none", "wvt")
    env['MESH_STORAGE'] = ARGUMENTS.get('MESH_STORAGE', 'wvt')
    # Support of Provisioner Role
    env['MESH_PROVER'] = ARGUMENTS.get('MESH_PROVER', 'on')
    # Support of Unprovisioned Role
    env['MESH_PROVEE'] = ARGUMENTS.get('MESH_PROVEE', 'off')

    ###################################################
    # Mesh Models
    ###################################################
    # Support of all Models
    env['MESH_MDL_ALL'] = ARGUMENTS.get('MESH_MDL_ALL', 'off')
    # Support of Generic Server Models
    env['MESH_MDL_GENS'] = ARGUMENTS.get('MESH_MDL_GENS', 'off')
    # Support of Generic Client Models
    env['MESH_MDL_GENC'] = ARGUMENTS.get('MESH_MDL_GENC', 'off')
    # Support of Lighting Server Models
    env['MESH_MDL_LIGHTS'] = ARGUMENTS.get('MESH_MDL_LIGHTS', 'off')
    # Support of Lighting Client Models
    env['MESH_MDL_LIGHTC'] = ARGUMENTS.get('MESH_MDL_LIGHTC', 'off')
    # Support of Sensor Server Models (Not yet supported)
    env['MESH_MDL_SENSS'] = ARGUMENTS.get('MESH_MDL_SENSS', 'off')
    # Support of Sensor Client Models (Not yet supported)
    env['MESH_MDL_SENSC'] = ARGUMENTS.get('MESH_MDL_SENSC', 'off')
    # Support of Time and Scene Server Models (Not yet supported)
    env['MESH_MDL_TSCNS'] = ARGUMENTS.get('MESH_MDL_TSCNS', 'off')
    # Support of Time and Scene Client Models (Not yet supported)
    env['MESH_MDL_TSCNC'] = ARGUMENTS.get('MESH_MDL_TSCNC', 'off')

    ###################################################
    # Profiles
    ###################################################
    # All Profiles
    env['ALLPRF'] = ARGUMENTS.get('ALLPRF', 'off')
    # Number of Profile Tasks allocated
    env['NBPRF'] = ARGUMENTS.get('NBPRF', '10')

    # Device Information Service Client
    env['DISC'] = ARGUMENTS.get('DISC', env['ALLPRF'])
    # Device Information Service Server
    env['DISS'] = ARGUMENTS.get('DISS', env['ALLPRF'])
    # Proximity monitor
    env['PXPM'] = ARGUMENTS.get('PXPM', env['ALLPRF'])
    # Proximity reporter
    env['PXPR'] = ARGUMENTS.get('PXPR', env['ALLPRF'])
    # Find me locator
    env['FMPL'] = ARGUMENTS.get('FMPL', env['ALLPRF'])
    # Find me target
    env['FMPT'] = ARGUMENTS.get('FMPT', env['ALLPRF'])
    # Health thermometer collector
    env['HTPC'] = ARGUMENTS.get('HTPC', env['ALLPRF'])
    # Health thermometer
    env['HTPT'] = ARGUMENTS.get('HTPT', env['ALLPRF'])
    # Blood Pressure collector
    env['BLPC'] = ARGUMENTS.get('BLPC', env['ALLPRF'])
    # Blood Pressure Sensor
    env['BLPS'] = ARGUMENTS.get('BLPS', env['ALLPRF'])
    # Heart Rate collector
    env['HRPC'] = ARGUMENTS.get('HRPC', env['ALLPRF'])
    # Heart Rate Sensor
    env['HRPS'] = ARGUMENTS.get('HRPS', env['ALLPRF'])
    # Time Client
    env['TIPC'] = ARGUMENTS.get('TIPC', env['ALLPRF'])
    # Time Server
    env['TIPS'] = ARGUMENTS.get('TIPS', env['ALLPRF'])
    # Scan Parameter Client
    env['SCPPC'] = ARGUMENTS.get('SCPPC', env['ALLPRF'])
    # Scan Parameter Server
    env['SCPPS'] = ARGUMENTS.get('SCPPS', env['ALLPRF'])
    # Battery Service Client
    env['BASC'] = ARGUMENTS.get('BASC', env['ALLPRF'])
    # Battery Service Server
    env['BASS'] = ARGUMENTS.get('BASS', env['ALLPRF'])
    # HID Profile Device
    env['HOGPD'] = ARGUMENTS.get('HOGPD', env['ALLPRF'])
    # HID Profile Boot Host
    env['HOGPBH'] = ARGUMENTS.get('HOGPBH', env['ALLPRF'])
    # HID Profile Report Host
    env['HOGPRH'] = ARGUMENTS.get('HOGPRH', env['ALLPRF'])
    # Glucose Collector
    env['GLPC'] = ARGUMENTS.get('GLPC', env['ALLPRF'])
    # Glucose Sensor
    env['GLPS'] = ARGUMENTS.get('GLPS', env['ALLPRF'])
    # Running Speed and Cadence Client
    env['RSCPC'] = ARGUMENTS.get('RSCPC', env['ALLPRF'])
    # Running Speed and Cadence Server
    env['RSCPS'] = ARGUMENTS.get('RSCPS', env['ALLPRF'])
    # Cycling Speed and Cadence Client
    env['CSCPC'] = ARGUMENTS.get('CSCPC', env['ALLPRF'])
    # Cycling Speed and Cadence Server
    env['CSCPS'] = ARGUMENTS.get('CSCPS', env['ALLPRF'])
    # Cycling Power Client
    env['CPPC'] = ARGUMENTS.get('CPPC', env['ALLPRF'])
    # Cycling Power Server
    env['CPPS'] = ARGUMENTS.get('CPPS', env['ALLPRF'])
    # Location and Navigation Client
    env['LANC'] = ARGUMENTS.get('LANC', env['ALLPRF'])
    # Location and Navigation Server
    env['LANS'] = ARGUMENTS.get('LANS', env['ALLPRF'])
    # Alert Notification Client
    env['ANPC'] = ARGUMENTS.get('ANPC', env['ALLPRF'])
    # Alert Notification Server
    env['ANPS'] = ARGUMENTS.get('ANPS', env['ALLPRF'])
    # Phone Alert Status Client
    env['PASPC'] = ARGUMENTS.get('PASPC', env['ALLPRF'])
    # Phone Alert Status Server
    env['PASPS'] = ARGUMENTS.get('PASPS', env['ALLPRF'])
    #  Internet Protocol Support Profile Client
    env['IPSC'] = ARGUMENTS.get('IPSC', env['ALLPRF'])
    #  Internet Protocol Support Profile Server
    env['IPSS'] = ARGUMENTS.get('IPSS', env['ALLPRF'])
    #  Environmental Sensing Client
    env['ENVC'] = ARGUMENTS.get('ENVC', env['ALLPRF'])
    #  Environmental Sensing Server
    env['ENVS'] = ARGUMENTS.get('ENVS', env['ALLPRF'])
    #  Weight Scale Client
    env['WSCC'] = ARGUMENTS.get('WSCC', env['ALLPRF'])
    #  Weight Scale Server
    env['WSCS'] = ARGUMENTS.get('WSCS', env['ALLPRF'])
    #  Body Composition Client
    env['BCSC'] = ARGUMENTS.get('BCSC', env['ALLPRF'])
    #  Body Composition Server
    env['BCSS'] = ARGUMENTS.get('BCSS', env['ALLPRF'])
    #  User Data Service Server
    env['UDSS'] = ARGUMENTS.get('UDSS', env['ALLPRF'])
    #  User Data Service Client
    env['UDSC'] = ARGUMENTS.get('UDSC', env['ALLPRF'])
    #   Wireless Power Transfer Profile Server
    env['WPTS'] = ARGUMENTS.get('WPTS', env['ALLPRF'])
    #   Wireless Power Transfer Profile Client
    env['WPTC'] = ARGUMENTS.get('WPTC', env['ALLPRF'])
    #   Pulse Oximeter Profile Server
    env['PLXS'] = ARGUMENTS.get('PLXS', env['ALLPRF'])
    #   Pulse Oximeter Profile Client
    env['PLXC'] = ARGUMENTS.get('PLXC', env['ALLPRF'])
    #   Continuous Glucose Monitoring Server
    env['CGMS'] = ARGUMENTS.get('CGMS', env['ALLPRF'])
    #   Continuous Glucose Monitoring Client
    env['CGMC'] = ARGUMENTS.get('CGMC', env['ALLPRF'])
    #   Coordinated Set Identification Set Member
    env['CSISM'] = ARGUMENTS.get('CSISM', env['ALLPRF'])
    #   Coordinated Set Identification Set Coordinator
    env['CSISC'] = ARGUMENTS.get('CSISC', env['ALLPRF'])
    #   Object Transfer Server
    env['OTS'] = ARGUMENTS.get('OTS', env['ALLPRF'])
    #   Object Transfer Client
    env['OTC'] = ARGUMENTS.get('OTC', env['ALLPRF'])

    ###################################################
    # Internal Applications
    ###################################################
    # Application type (off, ht, hid, audio, mesh)
    env['APP'] = ARGUMENTS.get('APP', 'off')

    ###################################################
    # RiCow/BlueGRiP optional drivers
    ###################################################
    # RTC
    env['RTC'] = ARGUMENTS.get('RTC', 'off')
    # PS2
    env['PS2'] = ARGUMENTS.get('PS2', 'off')

    # verbose level: 0 by default (0 or 1 supported)
    env['VERBOSE'] = int(ARGUMENTS.get('V'      , 0))
    # save temporary files: 0 by default (0 or 1 supported)
    env['SAVETMP'] = int(ARGUMENTS.get('SAVETMP', 0))
    # only for RVDS: remarks enabled (0 or 1 supported)
    env['REM'] = int(ARGUMENTS.get('REM'    , 0))
    # coverage enabled: 0by default
    env['COV'] = int(ARGUMENTS.get('COV'    , 0))
    env['RUN'] = int(ARGUMENTS.get('RUN'    , 0))

    # only for embedded compilation: CPU type
    env['CPU'] = ARGUMENTS.get('CPU' , '')
    # consider warning as error
    env['WARN'] = ARGUMENTS.get('WARN', 'on')

    # enable CPU clock gating
    env['SUPPORT_PROCESSOR_IDLE'] = ARGUMENTS.get('SUPPORT_PROCESSOR_IDLE', 'off')

    # byppass ripple calibration for HW cosim
    env['RP_HWSIM_BYPASS'] = ARGUMENTS.get('RP_HWSIM_BYPASS', 'off')

    # mws coexistence
    env['MWSCOEX'] = ARGUMENTS.get('MWSCOEX', 'off')
    # mws coexistence test mode
    env['MWSCOEXTST'] = ARGUMENTS.get('MWSCOEXTST', env['MWSCOEX'] and env['DBG'])
    # wlan coexistence
    env['WLCOEX'] = ARGUMENTS.get('WLCOEX', 'off')
    # wlan coexistence test mode
    env['WLCOEXTST'] = ARGUMENTS.get('WLCOEXTST', env['WLCOEX'] and env['DBG'])

    # Enables coverage
    env['COVERAGE'] = ARGUMENTS.get('COVERAGE', 'off')
    # simulation accelerator
    env['SIM_ACCEL'] = ARGUMENTS.get('SIM_ACCEL', 'off')

    # read piconet clock
    env['RD_PICONET_CLK'] = ARGUMENTS.get('RD_PICONET_CLK', 'on')

    #******************************
    # Static SW analysis          *
    #******************************
    # Get sparse program path
    path_sparse = env.WhereIs('sparse') or SCons.Util.WhereIs('sparse')
    if path_sparse:
        path_sparse = os.path.dirname(path_sparse)
        print '\n Info: SW analysis tool found:\n\t=> path:' + path_sparse
        print '\t=> SW will be analyzed during build\n'
        env.PrependENVPath('PATH', path_sparse)
        # Add library include path
        path_aps = env.WhereIs('aps-gcc') or SCons.Util.WhereIs('aps-gcc')
        path_aps = os.path.dirname(path_aps)
        path_aps_lib = os.path.join(path_aps, '../lib/gcc/aps/4.5.3/include')
#        print '[SPARSE] Add Cortus library include path: ' + path_aps_lib + '\n'
        env['LIBINC'] = '-I' + path_aps_lib
        # Insert analysis tool compiler wrapper
        env['ENV']['REAL_CC'] = env['CC']
        env['CC'] = 'cgcc -gcc-base-dir ' + path_aps + '/../aps/'
    else:
        print "\n Warning : SW analysis tool not found"
        print "\t=> check sparse is available on your environment (linux only)\n"

    if 'I' in ARGUMENTS:
        env['INST'] = ARGUMENTS['I']
    elif 'BLE_INSTALL' in os.environ:
        env['INST'] = os.environ['BLE_INSTALL']
    elif 'BT_INSTALL' in os.environ:
        env['INST'] = os.environ['BT_INSTALL']
    else:
        env['INST'] = ''

    runcov = int(ARGUMENTS.get('RUNCOV', 0))

    if runcov == 0:
        runcov = int(ARGUMENTS.get('COVRUN', 0))

    if runcov:
        env['COV'] = runcov
        env['RUN'] = runcov

    # Max command line length for the linker. 0 means disabled.
    # Work with gcc 4.2.x or above
    # Work with python-win32
    # Therefore, will fail with gcc-3 and python-cygwin
    if sys.platform == 'win32':
        env['MAXLINELENGTH'] = 8000
    elif sys.platform == 'cygwin':
        env['MAXLINELENGTH'] = 0
    else:
        env['MAXLINELENGTH'] = 8000

    # speed up?
    env.Decider('MD5')  # MD5-timestamp, MD5, timestamp-match
    # env.SourceCode('.', None)

    # set output strings
    if env['VERBOSE'] == 0:
        outstr_set(env, env['BUILDTOOL'])

    # if env['COV'] == 2:
    #    winbase = os.path.abspath('../..').replace('\\','\\\\\\\\')
    #    env['SED_SUBST_OBJ'] = "'/" + winbase + "/ s+\\\\\\\\+/+g'"
    #    env['SED_PATH'] = SCons.Util.WhereIs("sed.exe")

#-----------------------------------------------------------
# output strings
#-----------------------------------------------------------


OUTSTR = '%16s ${TARGET.file}'

OUTSTR_REG = '[py REG]'
OUTSTR_MIB = '[py MIB]'
OUTSTR_TTR = '[py TTR]'
OUTSTR_FLT = '[elf2bflt]'
OUTSTR_SEDX = '[sed exe]'
OUTSTR_SEDO = '[sed obj]'
OUTSTR_LC_I = '[lcov init]'
OUTSTR_LC_P = '[lcov proc]'
OUTSTR_LC_G = '[locv gen]'


def outstr_set(env, buildtool):

    cc_str = OUTSTR % ('[' + buildtool + '  CC]')
    ld_str = OUTSTR % ('[' + buildtool + '  LD]')
    as_str = OUTSTR % ('[' + buildtool + '  AS]')
    cxx_str = OUTSTR % ('[' + buildtool + '  CXX]')

    env.Replace(CCCOMSTR=cc_str)
    env.Replace(LINKCOMSTR=ld_str)
    env.Replace(ASCOMSTR=as_str)
    env.Replace(CXXCOMSTR=cxx_str)


def outstr_gen(s, target, source, env):
    for t in target:
        print '%16s ' % (env['OUTSTR']) + t.name


def outstr_utest(s, target, source, env):
    for t in target:
        print '%16s ' % ('[' + source[0].name + ']') + t.name


def outstr_inst(s, target, source, env):
    for t in target:
        print '%16s ' % ('[install]') + t.abspath


def outstr_date(s, target, source, env):
    for t in target:
        print '%16s ' % ('[py date]') + t.name


sys.path.append(ext_path('#/../tools/reg_xls2h'))
import reg_xls2h
import re


def build_reg(target, source, env):
    xlsname = os.path.normpath(str(source[0]))
    hname = os.path.normpath(str(target[0]))
    match = re.match("_(.*)", os.path.basename(hname))
    if match != None:
        hname = os.path.join(os.path.dirname(hname), match.group(1))

    regaddr = env.get('REGADDR')
    sheetname = env.get('SHEETNAME')
    regaccess = env.get('REGACCESS')
    regprefix = env.get('REGPREFIX')

    # print("build reg: %s %s %s"%(xlsname, hname, regaddr))

    # parse the XLS name
    try:
        regs = reg_xls2h.reg_xls2h(xlsname, sheetname, regaccess, regprefix, verbose=False)
        regs.read_xls()

        regs.gen_header("", regaddr, hname, env.get("FORSIMU") == "True",
                        env.get('REGFORMAT') == "long")
    except:
        print "Not able to generate header file reg_%s_%s.h, sheet maybe not exist" % (regprefix.lower(), sheetname.lower())


def build_regs(env, reg_list, forsimu, reg_build_dir):
    """Setup the build rules for the firmware or simulation registers from the list"""

    reg_build_dir = os.path.join(reg_build_dir, env['EXT_DIR'])

    if forsimu:
        # the registers build directory
        reg_build_dir = os.path.join(reg_build_dir, "reg/sim")
    else:
        # the registers build directory
        reg_build_dir = os.path.join(reg_build_dir, "reg/fw")

    # check if the registers build directory exists, if not create it
    if not os.path.isdir(reg_build_dir):
        os.makedirs(reg_build_dir)

    # loop on all the register definition
    for line in reg_list:
        # check that the format is met : .* blockname 0xXXXXXX (short|long) (sheetname)
        match = re.match("(.+)\s+([^ ]+)\s+(0x[0-9a-fA-F]+)\s+(.+)\s+(.+)\s+(short|long)\s*(\w+)?\s*(trace)?$", line)
        if match == None:
            error("reglist.txt", 1, "line '%s' does not match format" % (line,))

        # build the filename
        xlsname = ext_path(match.group(1)).strip()
        basename, ext = os.path.splitext(os.path.basename(xlsname))
        blockname = match.group(2)

        # substitute the environment variables in the path
        xlsname = env.subst(xlsname)

        # check that the input file exists
        if not os.path.isfile(xlsname):
            # If excel sheet does not exist, command is not added in the list
            # This is to avoid scons error when file is included under disabled
            # preprocessor flag
            continue

        # different cases for RF, modem, and everything else
        sheetname = "Registers"
        hname = os.path.join(reg_build_dir, "reg_" + blockname.lower())
        _hname = os.path.join(reg_build_dir, "_reg_" + blockname.lower())
        if match.group(7) != None:
            sheetname = match.group(7).strip()
            if sheetname != 'RF':
                hname += '_' + sheetname.lower()
                _hname += '_' + sheetname.lower()
        hname += ".h"
        _hname += ".h"

        if match.group(8) != None and env['TRC'] != 'off':
            env['TRC_REGS'].append((xlsname, sheetname, regaccess))

        regaddr = match.group(3)
        regaccess = match.group(4)
        regprefix = match.group(5)
        regformat = match.group(6)

        # Take into account scripts modif also!
        Depends(hname, "#/../tools/reg_xls2h/reg_xls2h.py")
        Depends(hname, "#/../tools/reg_xls2h/reg_xls2h_h.py")
        Depends(hname, "#/../tools/reg_xls2h/reg_xls2h_xls.py")
        Depends(_hname, "#/../tools/reg_xls2h/reg_xls2h.py")
        Depends(_hname, "#/../tools/reg_xls2h/reg_xls2h_h.py")
        Depends(_hname, "#/../tools/reg_xls2h/reg_xls2h_xls.py")

        # command to run
        env.Command(hname, xlsname, build_reg, REGADDR=regaddr, FORSIMU=str(forsimu),
                    REGACCESS=regaccess, REGPREFIX=regprefix, REGFORMAT=regformat, SHEETNAME=sheetname, PRINT_CMD_LINE_FUNC=outstr_gen,
                    OUTSTR=OUTSTR_REG)

        env.Command(_hname, xlsname, build_reg, REGADDR=regaddr, FORSIMU=str(forsimu),
                    REGACCESS=regaccess, REGPREFIX=regprefix, REGFORMAT=regformat, SHEETNAME=sheetname, PRINT_CMD_LINE_FUNC=outstr_gen,
                    OUTSTR=OUTSTR_REG)


def modules_import(env, modules_list, abs_path):
    """Import sourcelist and includelist from modules"""
    inclist = []
    srclist = []

    for module in modules_list:
        inclist += [join(abs_path, module, 'api')]
        srclist += file_list_read(env, join(abs_path, module, 'sourcelist.txt'), join(module, 'src'))

    return inclist, srclist


def file_list_read(env, filelist_name, append_path=''):
    """Read a list from a file"""
    filelist = []

    try:
        fin = open(filelist_name, 'rU')
    except:
        print("Cannot open list file: " + filelist_name)
        sys.exit()

    filter = False
    for line in fin:
        # remove leading and trailing trash
        line = line.strip()

        cond_pattern = re.compile("^#if (.*)$").match(line)
        else_cond_pattern = re.compile("^#else .*$").match(line)
        end_cond_pattern = re.compile("^#endif .*$").match(line)

        if (cond_pattern != None):
            condition = "if not(%s): filter = True" % (cond_pattern.group(1))
            exec condition

        elif (else_cond_pattern != None):
            filter = not filter
        elif (end_cond_pattern != None):
            filter = False

        elif line and line[0] != '#' and (not filter):
            # print "added:", line
            filelist += [join(append_path, line)]

    fin.close()

    return filelist


def load_script(file):
    script = ""
    try:
        script_file = open(file, 'r')
        for line in script_file.readlines():
            script += line
        script_file.close()
    except:
        pass

    return script


def action_sed_obj(target, source, env):

    gcno = str(target[0]).replace('.obj', '.gcno')

    if os.access(gcno, os.W_OK):
        os.spawnl(os.P_WAIT, env['SED_PATH'], "sed", "-b", "-i", "-e", env['SED_SUBST_OBJ'], gcno)

    return 0


def build_object(env, src_list, src_dir, obj_dir, build_dir=""):

    fake_src_list = []
    fake_src_list2 = []
    preproc_src_list = []
    for source in src_list:
        # prep paths
        fake_file = join(obj_dir, build_dir, source)
        fake_dir = os.path.dirname(fake_file)
        real_dir = os.path.dirname(join(src_dir, source))

        # print "VAR: %80s <-> %s" % (fake_dir, real_dir)
        # translate object directory into source directory
        env.VariantDir(fake_dir, real_dir, duplicate=0)

        #
        # The object to the build list
        #
        # Special case for RiCow boot file that must NOT be comipled with option flto
        # Actually the only way to change the compile option for some files is to modify the
        # environment applied to these files. The hook has been implemented here until
        # a solution for applying file-specific options is available
        #
        if re.search("boot\.c", source) or re.search("interrupt\.c", source):
            fake_src_list2.append(fake_file)
        else:
            fake_src_list.append(fake_file)
            fake_file_split = fake_file.rsplit('.', 1)
            if (fake_file_split[1] == 'c'):
                env['SRC_LIST'].append(join(src_dir, source))
                preproc_file = fake_file_split[0] + '.i'
                preproc_src_list.append(preproc_file)

    env['PREPROC_SRC'] += preproc_src_list

    # build the object files
    objlist = env.Object(fake_src_list)

    # Add the specific file with their options modification
    if len(fake_src_list2):
        env2 = env.Clone()
        env2['FLTO'] = ''
        objlist.append(env2.Object(fake_src_list2))

    if env['COV'] and GetOption('clean'):
        for obj in objlist:
            # print "remove? ", str(obj).replace('.obj', '.gcno')
            Execute(Delete(str(obj).replace(env['OBJSUFFIX'], '.gcno')))
            Execute(Delete(str(obj).replace(env['OBJSUFFIX'], '.gcda')))
    #    else:
    #        for obj in objlist:
    #            #env.AddPostAction(obj, Action(action_sed_obj, string_sed_obj))
    #
    #            env.AddPostAction(obj, Action(action_sed_obj, '%16s ${TARGET.filebase}.gcno' % (OUTSTR_SEDO)))

    return objlist


def rvds_elf2bin(env, target, source):
    OUTSTR_ELF = '[rvds ELF]'
    return env.Command(target + '.bin', source, 'fromelf -c --bin --output $TARGET $SOURCE',
                       PRINT_CMD_LINE_FUNC=outstr_gen, OUTSTR=OUTSTR_ELF)


def arm_none_eabi_elf2bin(env, target, source):
    OUTSTR_ELF = '[gcc ELF]'
    return env.Command(target + '.bin', source, 'arm-none-eabi-objcopy -v -O binary $SOURCE $TARGET',
                       PRINT_CMD_LINE_FUNC=outstr_gen, OUTSTR=OUTSTR_ELF)


def aps_elf2bin(env, target, source):
    OUTSTR_ELF = '[aps ELF]'
    return env.Command(target + '.bin', source, 'aps-objcopy -O binary -R .lpus_bss $SOURCE $TARGET',
                       PRINT_CMD_LINE_FUNC=outstr_gen, OUTSTR=OUTSTR_ELF)


def riscv_elf2bin(env, target, source):
    OUTSTR_ELF = '[riscv ELF]'
    return env.Command(target + '.bin', source, 'riscv32-unknown-elf-objcopy -O binary -R .lpus_bss $SOURCE $TARGET',
                       PRINT_CMD_LINE_FUNC=outstr_gen, OUTSTR=OUTSTR_ELF)


def gcov_cygwin(env, target):

    winconf = os.path.abspath('..').replace('\\', '/')
    cygconf = '/cygdrive/' + winconf[0].lower() + winconf[2:]
    winbuild = os.path.abspath(ext_path(env['OBJ_DIR'])) + '\\'

    # awfull bug in scons/python/cygwin: if '*' in the argument, '\' must be duplicated!
    # winbuild = winbuild.replace('\\', '\\\\\\\\')

    sed_subst = "'s+" + cygconf + "/" + winbuild.replace('\\', '\\\\\\\\') + "\\(.*\\)\\.gcda" \
                "+" + winbuild.replace('\\', '/') + "\\1\\.gcda\\x00" + cygconf + "+g'"

    action_cmd = "sed -b -i " + sed_subst + " " + str(target[0])
    action_str = '%16s $TARGET.name' % (OUTSTR_SEDX)
    env.AddPostAction(target, Action(action_cmd, action_str))


def static_analysis(tool_name, build_dir, includelist, env):
    if tool_name == 'cppcheck':
        sources = []
        includes = []
        for src in env['SRC_LIST']:
            pos = src.find('$')
            while pos != -1:
                stop = src.find('\\', pos)
                if stop == -1:
                    stop = src.find('/', pos)
                if stop == -1:
                    stop = src.find('}', pos)
                    if stop > -1: stop += 1
                if stop == -1:
                    var = src[pos:]
                else:
                    var = src[pos:stop]

                key = var[1:].replace('{', '').replace('}', '')
                src = src.replace(var, env[key])
                pos = src.find('$', pos)
            sources.append(src)

        for inc in includelist:
            pos = inc.find('$')
            while pos != -1:
                stop = inc.find('\\', pos)
                if stop == -1:
                    stop = inc.find('/', pos)
                if stop == -1:
                    stop = inc.find('}', pos)
                    if stop > -1: stop += 1
                if stop == -1:
                    var = inc[pos:]
                else:
                    var = inc[pos:stop]

                key = var[1:].replace('{', '').replace('}', '')
                inc = inc.replace(var, env[key])
                pos = inc.find('$', pos)
            includes.append(inc)
        text = True
        if sys.platform == "win32" or sys.platform == 'cygwin':
            cmd = ext_path('#/../tools/analysis_tools/Cppcheck/cppcheck.exe')
            html = True
        elif sys.platform == "linux2":
            cmd = ext_path('#/../tools/analysis_tools/Cppcheck/cppcheck')
            html = False
        options = ['--template=gcc', '--enable=all', '--std=posix', '--std=c99', '--language=c', '--suppress=missingIncludeSystem', '-D__GNUC__']
        if env['CPPCHECK_ALL_CFG'] == 'on':
            options.append('--force')
        else:
            options += ['-D%s' % (e) for e in env['CPPDEFINES']]
        options += ['-I%s' % (e) for e in includes]
        txt_file = os.path.join(build_dir, 'analysis', 'cppcheck', 'result.txt')

        if env['CPPCHECK_MISRA'] == 'on':
            options.append('--addon=misra.py')
        if text:
            if not os.path.exists(os.path.dirname(txt_file)):
                os.makedirs(os.path.dirname(txt_file))
            args = [cmd] + options + sources
            f_err = open(txt_file, "wb")
            p = subprocess.Popen(
                args,
                stderr=f_err,
                universal_newlines=True)
            p.communicate()
            f_err.close()
            print "%s %s %s" % (cmd, options, sources)

        if html:
            import pkg_resources
            options.append('--xml')
            options.append('--xml-version=2')
            xml_file = os.path.join(build_dir, 'analysis', 'cppcheck', 'result.xml')
            html_report_tool = os.path.join(os.path.dirname(cmd), 'htmlreport', 'cppcheck-htmlreport.py')
            html_report_path = os.path.join(os.path.dirname(xml_file), 'htmlreport')

            try:
                pkg_resources.get_distribution('pygments')
            except pkg_resources.DistributionNotFound:
                path = os.path.join(os.path.dirname(html_report_tool), 'Pygments-2.2.0-py2.py3-none-any.whl')
                pip.main(['install', path])

            if not os.path.exists(html_report_path):
                os.makedirs(html_report_path)
            args = [cmd] + options + sources

            f_err = open(xml_file, "wb")
            p = subprocess.Popen(
                                 args,
                                 stderr=f_err,
                                 universal_newlines=True)
            p.communicate()
            f_err.close()

            args = ["python", html_report_tool, "--file=" + xml_file, "--report-dir=" + html_report_path, "--source-dir=" + env['SRC_DIR'][0]] + env['SRC_DIR'][1:] + includes
            p = subprocess.Popen(args)
            p.communicate()
        fd = open(txt_file, 'r')
        print fd.read()
        fd.close()
        print "%s %s %s" % (cmd, ' '.join(options), ' '.join(sources))
    elif tool_name == 'flawfinder':
        sources = ' '.join(env['SRC_DIR'])
        cmd = ext_path('#/../tools/analysis_tools/flawfinder-1.31/flawfinder')
        options = "-H -C -c %s" % (sources)
        html_file = os.path.join(build_dir, 'analysis', 'flawfinder', 'result.html')

        if not os.path.exists(os.path.dirname(html_file)):
            os.makedirs(os.path.dirname(html_file))

        args = "python %s %s" % (cmd, options)
        f_out = open(html_file, "wb")
        p = subprocess.Popen(
                             args,
                             env=os.environ.copy(),
                             stdout=f_out,
                             shell=True,
                             universal_newlines=True)
        p.communicate()
        f_out.close()

#-----------------------------------------------------------
# build string
#-----------------------------------------------------------


build_string_file = '#../src/build/build_version.c'


def get_id_string():
    """ Return info line with logname + date + time
    """
    return os.environ.get('LOGNAME', '-') + \
        datetime.datetime.today().strftime(' %b %d %Y %H:%M:%S')


def build_version_cmd(target, source, env):
    """ SCons command generating the build_version.c file. This file must be generated;
        it cannot be commited because of its frequent modifications
    """

    f = open(target[0].path, 'w')
    f.write('// autmatically generated by SCons before each link\n'
              + '#include "version.h"\n'
              + 'const char ble_version_str[] = BLE_VERSION_STR;\n'
              + 'const char ble_version_date[] = BLE_VERSION_DATE;\n'
              + 'const char ble_build_date[] = "' + get_id_string() + '";\n')
    f.close()


def build_version_add(nodes, env):
    """ Register the command generating build_version.c and add it to the nodes
    """
    env.Command(build_string_file, nodes, build_version_cmd,
                PRINT_CMD_LINE_FUNC=outstr_date)

    nodes += [build_string_file]


#-----------------------------------------------------------
# stop build
#-----------------------------------------------------------
def stop_build():
    """Parameter Error. """

    print("\nBuild Configuration Error!\n")

    sys.exit()
