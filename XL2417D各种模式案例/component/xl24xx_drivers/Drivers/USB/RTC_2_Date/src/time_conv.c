/*!
 * \file      time_conv.c
 *
 * \brief     Target time convert implementation
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 *
 *
 *
 *
 * \author     深圳市芯岭技术有限公司
 *
 * \author     ( xinlinggo.com )
 */

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "time_conv.h"

/*------------------------------------------------------------------------------------
                                            Functions
 ------------------------------------------------------------------------------------*/
/**
 * @brief       UTC second convert to date and time.
 * @details
 * @param[in]   uint32_t - utc_sec
 * @param[out]  void
 * @retval      DateTime_t
 * @retval      void
 * @par identifier
 *              reserve
 * @par other
 *              void
 * @par change log
 *              Alex created on 2022-09-09
 */
DateTime_t UTC_SecToDate(uint32_t utc_sec)
{
    Utc_Date_t tmp;
    DateTime_t ret;

    tmp       = *localtime(&utc_sec);

    ret.year  = tmp.tm_year;
    ret.month = tmp.tm_mon;
    ret.day   = tmp.tm_mday;
    ret.hour  = tmp.tm_hour;
    ret.min   = tmp.tm_min;
    ret.sec   = tmp.tm_sec;
    ret.week  = tmp.tm_wday;

    return ret;
}

/**
 * @brief       Convert the date in the UTC time zone to the date in the
 * corresponding time zone.
 * @details
 * @param[in]   int8_t - zone_num
 *              uint16_t - year_base
 *              uint8_t - u_year, u_month, u_day, u_hour, u_min, u_sec, u_week
 * @param[out]  void
 * @retval      DateTime_t
 * @retval      void
 * @par identifier
 *              reserve
 * @par other
 *              void
 * @par change log
 *              Alex created on 2022-09-09
 */
DateTime_t UTC_DateToZoneDate(int8_t zone_num, uint16_t year_base,
                              uint8_t u_year, uint8_t u_month, uint8_t u_day,
                              uint8_t u_hour, uint8_t u_min, uint8_t u_sec,
                              uint8_t u_week)
{
    DateTime_t zonedate;
    int t_year          = 0;
    int lastday         = 0; // last day of the month
    int lastmon_lastday = 0; // last day of last month
    int8_t t_hour       = 0;

    t_year              = u_year - 100 + year_base;
    zonedate.month      = u_month + 1;
    zonedate.day        = u_day;
    zonedate.hour       = u_hour;
    zonedate.min        = u_min;
    zonedate.sec        = u_sec;
    zonedate.week       = u_week;

    // Determine days by month
    if (M_JAN == zonedate.month || M_MAR == zonedate.month ||
        M_MAY == zonedate.month || M_JUL == zonedate.month ||
        M_AUG == zonedate.month || M_OCT == zonedate.month ||
        M_DEC == zonedate.month) {
        lastday = 31;
        if (M_MAR == zonedate.month) {
            // leap year determination
            if ((t_year % 400 == 0) || (t_year % 4 == 0 && t_year % 100 != 0))
                lastmon_lastday = 29;
            else
                lastmon_lastday = 28;
        }
        if (M_AUG == zonedate.month)
            lastmon_lastday = 31;
    } else if (M_APR == zonedate.month || M_JUN == zonedate.month ||
               M_SEP == zonedate.month || M_NOV == zonedate.month) {
        lastday         = 30;
        lastmon_lastday = 31;
    } else {
        lastmon_lastday = 31;
        // leap year determination
        if ((t_year % 400 == 0) || (t_year % 4 == 0 && t_year % 100 != 0))
            lastday = 29;
        else
            lastday = 28;
    }

    t_hour = (int8_t)zonedate.hour + zone_num;
    if (t_hour >= 24) {
        zonedate.hour  = (uint8_t)t_hour - 24;
        zonedate.day  += 1;
        if (zonedate.day > lastday) {
            zonedate.day   -= lastday;
            zonedate.month += 1;
            if (zonedate.month > M_DEC) {
                zonedate.month -= M_DEC;
                t_year         += 1;
            }
        }

        if (zonedate.week < 6)
            zonedate.week += 1;
        else
            zonedate.week = 0;
    } else if (t_hour < 0) {
        zonedate.hour  = (uint8_t)(t_hour + 24);
        zonedate.day  -= 1;
        if (zonedate.day == 0) {
            zonedate.day    = lastmon_lastday;
            zonedate.month -= 1;
            if (zonedate.month == 0) {
                zonedate.month  = M_DEC;
                t_year         -= 1;
            }
        }

        if ((zonedate.week > 0) && (zonedate.week <= 6))
            zonedate.week -= 1;
        else
            zonedate.week = 6;
    } else
        zonedate.hour = t_hour;

    zonedate.year = t_year - year_base;

    return zonedate;
}
