/**
  ******************************************************************************
  * @file    STM32RTC.h
  * @author  Frederic Pillon
  * @brief   Provides an RTC interface for Arduino.
  *
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT(c) 2020 STMicroelectronics</center></h2>
  *
  * Redistribution and use in source and binary forms, with or without modification,
  * are permitted provided that the following conditions are met:
  *   1. Redistributions of source code must retain the above copyright notice,
  *      this list of conditions and the following disclaimer.
  *   2. Redistributions in binary form must reproduce the above copyright notice,
  *      this list of conditions and the following disclaimer in the documentation
  *      and/or other materials provided with the distribution.
  *   3. Neither the name of STMicroelectronics nor the names of its contributors
  *      may be used to endorse or promote products derived from this software
  *      without specific prior written permission.
  *
  * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
  * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
  * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
  * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
  * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *
  ******************************************************************************
  */

#ifndef __STM32_RTC_H
#define __STM32_RTC_H

#include "Arduino.h"
#if defined(STM32_CORE_VERSION) && (STM32_CORE_VERSION  <= 0x020C0000)
  #error "This library is not compatible with core version used. Please update the core."
#endif
#include "rtc.h"
// Check if RTC HAL is enabled
#if (!defined(HAL_RTC_MODULE_ENABLED) && (!defined(USE_HAL_RTC_MODULE) || \
    (defined(USE_HAL_RTC_MODULE) && (USE_HAL_RTC_MODULE == 0))))
#error "HAL RTC module is not enabled."
#endif
#include <time.h>

/**
 * @brief STM32 RTC library version number
 */
#define STM32_RTC_VERSION_MAJOR    (0x02U) /*!< [31:24] major version */
#define STM32_RTC_VERSION_MINOR    (0x00U) /*!< [23:16] minor version */
#define STM32_RTC_VERSION_PATCH    (0x00U) /*!< [15:8]  patch version */
/*
 * Extra label for development:
 * 0: official release
 * [1-9]: release candidate
 * F[0-9]: development
 */
#define STM32_RTC_VERSION_EXTRA    (0x00U) /*!< [7:0]  extra version */
#define STM32_RTC_VERSION          ((STM32_RTC_VERSION_MAJOR << 24U)\
                                        |(STM32_RTC_VERSION_MINOR << 16U)\
                                        |(STM32_RTC_VERSION_PATCH << 8U )\
                                        |(STM32_RTC_VERSION_EXTRA))


#if defined(RCC_RTC_WDG_BLEWKUP_CLKSOURCE_HSI64M_DIV2048) || defined(RCC_RTC_WDG_SUBG_LPAWUR_LCD_LCSC_CLKSOURCE_DIV512)
#define IS_CLOCK_SOURCE(SRC) (((SRC) == STM32RTC::LSI_CLOCK) || ((SRC) == STM32RTC::LSE_CLOCK) ||\
                              ((SRC) == STM32RTC::HSI_CLOCK))
#else
#define IS_CLOCK_SOURCE(SRC) (((SRC) == STM32RTC::LSI_CLOCK) || ((SRC) == STM32RTC::LSE_CLOCK) ||\
                              ((SRC) == STM32RTC::HSE_CLOCK))
#endif /* RCC_RTC_WDG_BLEWKUP_CLKSOURCE_HSI64M_DIV2048 || RCC_RTC_WDG_SUBG_LPAWUR_LCD_LCSC_CLKSOURCE_DIV512 */
#define IS_HOUR_FORMAT(FMT)  (((FMT) == STM32RTC::HOUR_12) || ((FMT) == STM32RTC::HOUR_24))

/**
 * @brief Controls the RTC peripheral on an STM32 board.
 *
 * Use getInstance() to access the single library instance.
 */
class STM32RTC {
  public:

    /** @brief Selects the RTC hour display format. */
    enum Hour_Format : uint8_t {
      HOUR_12 = HOUR_FORMAT_12,
      HOUR_24 = HOUR_FORMAT_24
    };

    /** @brief Selects the AM or PM period in 12-hour format. */
    enum AM_PM : uint8_t {
      AM = HOUR_AM,
      PM = HOUR_PM
    };

    /** @brief Selects BCD, binary, or combined RTC mode. */
    enum Binary_Mode : uint8_t {
      MODE_BCD = MODE_BINARY_NONE,
      MODE_BIN = MODE_BINARY_ONLY,
      MODE_MIX = MODE_BINARY_MIX
    };

    /** @brief Selects which RTC fields must match for an alarm. */
    enum Alarm_Match : uint8_t {
      MATCH_OFF          = OFF_MSK,                          // Never
      MATCH_SUBSEC       = SUBSEC_MSK,                       // Every Subsecond
      MATCH_SS           = SS_MSK,                           // Every Minute
      MATCH_MMSS         = SS_MSK | MM_MSK,                  // Every Hour
      MATCH_HHMMSS       = SS_MSK | MM_MSK | HH_MSK,         // Every Day
      MATCH_DHHMMSS      = SS_MSK | MM_MSK | HH_MSK | D_MSK, // Every Month
      /* NOTE: STM32 RTC can't assign a month or a year to an alarm. Those enum
      are kept for compatibility but are ignored inside enableAlarm(). */
      MATCH_MMDDHHMMSS   = SS_MSK | MM_MSK | HH_MSK | D_MSK | M_MSK,
      MATCH_YYMMDDHHMMSS = SS_MSK | MM_MSK | HH_MSK | D_MSK | M_MSK | Y_MSK
    };

    /** @brief Selects the input clock source for the RTC. */
    enum Source_Clock : uint8_t {
      LSI_CLOCK = ::LSI_CLOCK,
      LSE_CLOCK = ::LSE_CLOCK,
#if defined(RCC_RTC_WDG_BLEWKUP_CLKSOURCE_HSI64M_DIV2048) || defined(RCC_RTC_WDG_SUBG_LPAWUR_LCD_LCSC_CLKSOURCE_DIV512)
      HSI_CLOCK = ::HSI_CLOCK,
#else
      HSE_CLOCK = ::HSE_CLOCK
#endif /* RCC_RTC_WDG_BLEWKUP_CLKSOURCE_HSI64M_DIV2048 || RCC_RTC_WDG_SUBG_LPAWUR_LCD_LCSC_CLKSOURCE_DIV512 */
    };

    /** @brief Identifies an RTC alarm. */
    enum Alarm : uint32_t {
      ALARM_A = ::ALARM_A,
#if defined(ALARM_B_AVAILABLE)
      ALARM_B = ::ALARM_B
#endif
    };

    /**
     * @brief Returns the singleton RTC controller.
     * @return Reference to the library's sole STM32RTC instance.
     */
    static STM32RTC &getInstance()
    {
      static STM32RTC instance; // Guaranteed to be destroyed.
      // Instantiated on first use.
      return instance;
    }

    STM32RTC(STM32RTC const &)        = delete;
    void operator=(STM32RTC const &)  = delete;

    /**
     * @brief Initializes the RTC and optionally resets its time.
     * @param resetTime Set true to reset the RTC registers.
     * @param format Hour format to use.
     */
    void begin(bool resetTime, Hour_Format format = HOUR_24);
    /**
     * @brief Initializes the RTC without resetting its current time.
     * @param format Hour format to use.
     */
    void begin(Hour_Format format = HOUR_24);

    /** @brief Deinitializes the RTC and clears registered callbacks. */
    void end(void);

#if !defined(USE_HALV2_DRIVER)
    // Could be used to mix Arduino API and STM32Cube HAL API (ex: DMA). Use at your own risk.
    /**
     * @brief Returns the STM32 HAL RTC handle.
     * @return Pointer to the RTC handle.
     */
    RTC_HandleTypeDef *getHandle(void)
    {
      return RTC_GetHandle();
    }
#endif
    /**
     * @brief Returns the selected RTC input clock source.
     * @return The current RTC clock source.
     */
    Source_Clock getClockSource(void);
    /**
     * @brief Selects the RTC clock source and its prescalers.
     * @param source RTC input clock source.
     * @param predivA Asynchronous prescaler; use PREDIVA_MAX + 1 for automatic calculation.
     * @param predivS Synchronous prescaler; use PREDIVS_MAX + 1 for automatic calculation.
     *
     * Call before begin(). For a 1 Hz calendar clock, the source frequency divided by
     * ((predivA + 1) * (predivS + 1)) must equal 1 Hz.
     */
    void setClockSource(Source_Clock source, uint32_t predivA = (PREDIVA_MAX + 1), uint32_t predivS = (PREDIVS_MAX + 1));
    /**
     * @brief Reads the configured or calculated RTC prescalers.
     * @param predivA Receives the asynchronous prescaler.
     * @param predivS Receives the synchronous prescaler; unused on STM32F1.
     */
    void getPrediv(uint32_t *predivA, uint32_t *predivS);
    /**
     * @brief Sets the RTC prescalers.
     * @param predivA Asynchronous prescaler.
     * @param predivS Synchronous prescaler.
     *
     * Call before begin().
     */
    void setPrediv(uint32_t predivA, uint32_t predivS);

    /**
     * @brief Returns the current RTC operating mode.
     * @return The current binary mode.
     */
    Binary_Mode getBinaryMode(void);
    /**
     * @brief Selects BCD, binary, or mixed RTC operation.
     * @param mode Requested RTC mode; unsupported modes fall back to BCD.
     */
    void setBinaryMode(Binary_Mode mode);

    /**
     * @brief Enables an RTC alarm with the requested match fields.
     * @param match Fields that must match when the alarm fires.
     * @param name Alarm to enable.
     */
    void enableAlarm(Alarm_Match match, Alarm name = ALARM_A);
    /**
     * @brief Disables an RTC alarm.
     * @param name Alarm to disable; defaults to ALARM_A.
     */
    void disableAlarm(Alarm name = ALARM_A);

    /**
     * @brief Attaches a callback to an RTC alarm.
     * @param callback Function called when the alarm fires.
     * @param name Alarm that invokes the callback.
     */
    void attachInterrupt(voidFuncPtrParam callback, Alarm name);
    /**
     * @brief Attaches a callback and user data to an RTC alarm.
     * @param callback Function called when the alarm fires.
     * @param data User data passed to the callback.
     * @param name Alarm that invokes the callback.
     */
    void attachInterrupt(voidFuncPtrParam callback, void *data = nullptr, Alarm name = ALARM_A);
    /**
     * @brief Detaches the callback from an RTC alarm.
     * @param name Alarm whose callback will be detached.
     */
    void detachInterrupt(Alarm name = ALARM_A);

#ifdef ONESECOND_IRQn
    // Other mcu than stm32F1 will use the WakeUp feature to interrupt each second.
    /**
     * @brief Attaches a callback to the RTC one-second interrupt.
     * @param callback Function called once per second.
     */
    void attachSecondsInterrupt(voidFuncPtrParam callback);
    /** @brief Detaches the RTC one-second interrupt callback. */
    void detachSecondsInterrupt(void);

#endif /* ONESECOND_IRQn */
#ifdef STM32WLxx
    // STM32WLxx has a dedicated IRQ
    /**
     * @brief Attaches a callback to the RTC subsecond-underflow interrupt.
     * @param callback Function called when the subsecond counter underflows.
     * @note Available on STM32WLxx only.
     */
    void attachSubSecondsUnderflowInterrupt(voidFuncPtrParam callback);
    /** @brief Detaches the RTC subsecond-underflow interrupt callback. */
    void detachSubSecondsUnderflowInterrupt(void);
#endif /* STM32WLxx */
    // Kept for compatibility: use STM32LowPower library.
    /** @brief Compatibility method; use the STM32LowPower library for standby mode. */
    void standbyMode();

    /* Get Functions */

    /**
     * @brief Returns the current subsecond value in milliseconds.
     * @return Current subsecond value.
     */
    uint32_t getSubSeconds(void);
    /**
     * @brief Returns the current seconds value.
     * @return Seconds in the current minute.
     */
    uint8_t getSeconds(void);
    /**
     * @brief Returns the current minutes value.
     * @return Minutes in the current hour.
     */
    uint8_t getMinutes(void);
    /**
     * @brief Returns the current hours value.
     * @param period Optional pointer receiving AM or PM in 12-hour mode.
     * @return Current hour value.
     */
    uint8_t getHours(AM_PM *period = nullptr);
    /**
     * @brief Reads the current time.
     * @param hours Optional pointer receiving the hour value.
     * @param minutes Optional pointer receiving the minute value.
     * @param seconds Optional pointer receiving the second value.
     * @param subSeconds Optional pointer receiving the subsecond value in milliseconds.
     * @param period Optional pointer receiving AM or PM in 12-hour mode.
     */
    void getTime(uint8_t *hours, uint8_t *minutes, uint8_t *seconds, uint32_t *subSeconds, AM_PM *period = nullptr);

    /**
     * @brief Returns the current weekday.
     * @return Weekday value.
     */
    uint8_t getWeekDay(void);
    /**
     * @brief Returns the current day of the month.
     * @return Day value.
     */
    uint8_t getDay(void);
    /**
     * @brief Returns the current month.
     * @return Month value.
     */
    uint8_t getMonth(void);
    /**
     * @brief Returns the current year value.
     * @return Year value in the range 0-99.
     */
    uint8_t getYear(void);
    /**
     * @brief Reads the current date.
     * @param weekDay Optional pointer receiving the weekday.
     * @param day Optional pointer receiving the day of the month.
     * @param month Optional pointer receiving the month.
     * @param year Optional pointer receiving the year value.
     */
    void getDate(uint8_t *weekDay, uint8_t *day, uint8_t *month, uint8_t *year);

    /**
     * @brief Returns the alarm subsecond value in milliseconds.
     * @param name Alarm to read.
     * @return Alarm subsecond value.
     */
    uint32_t getAlarmSubSeconds(Alarm name = ALARM_A);
    /**
     * @brief Returns the alarm seconds value.
     * @param name Alarm to read.
     * @return Alarm seconds value.
     */
    uint8_t getAlarmSeconds(Alarm name = ALARM_A);
    /**
     * @brief Returns the alarm minutes value.
     * @param name Alarm to read.
     * @return Alarm minutes value.
     */
    uint8_t getAlarmMinutes(Alarm name = ALARM_A);
    /**
     * @brief Returns the alarm hours value.
     * @param name Alarm to read.
     * @return Alarm hours value.
     */
    uint8_t getAlarmHours(Alarm name);
    /**
     * @brief Returns the alarm hours value and optionally its AM/PM period.
     * @param period Optional pointer receiving AM or PM in 12-hour mode.
     * @param name Alarm to read.
     * @return Alarm hour value.
     */
    uint8_t getAlarmHours(AM_PM *period = nullptr, Alarm name = ALARM_A);

    /**
     * @brief Returns the alarm day of the month.
     * @param name Alarm to read.
     * @return Alarm day value.
     */
    uint8_t getAlarmDay(Alarm name = ALARM_A);

    // Kept for compatibility with Arduino RTCZero library.
    /**
     * @brief Returns zero; STM32 RTC alarms do not match a month.
     * @return Always zero.
     */
    uint8_t getAlarmMonth(void);
    /**
     * @brief Returns zero; STM32 RTC alarms do not match a year.
     * @return Always zero.
     */
    uint8_t getAlarmYear(void);

    /* Set Functions */

    /**
     * @brief Sets the current subsecond value in milliseconds.
     * @param subSeconds Subsecond value in the range 0-999.
     */
    void setSubSeconds(uint32_t subSeconds);
    /**
     * @brief Sets the current seconds value.
     * @param seconds Seconds value in the range 0-59.
     */
    void setSeconds(uint8_t seconds);
    /**
     * @brief Sets the current minutes value.
     * @param minutes Minutes value in the range 0-59.
     */
    void setMinutes(uint8_t minutes);
    /**
     * @brief Sets the current hour value and optional AM/PM period.
     * @param hours Hour value.
     * @param period AM or PM when using 12-hour format.
     */
    void setHours(uint8_t hours, AM_PM period = AM);
    /**
     * @brief Sets the current time.
     * @param hours Hour value.
     * @param minutes Minute value.
     * @param seconds Second value.
     * @param subSeconds Subsecond value in milliseconds.
     * @param period AM or PM when using 12-hour format.
     */
    void setTime(uint8_t hours, uint8_t minutes, uint8_t seconds, uint32_t subSeconds = 1000, AM_PM period = AM);

    /**
     * @brief Sets the current weekday.
     * @param weekDay Weekday value in the range 1-7 (Monday is 1).
     */
    void setWeekDay(uint8_t weekDay);
    /**
     * @brief Sets the current day of the month.
     * @param day Day value in the range 1-31.
     */
    void setDay(uint8_t day);
    /**
     * @brief Sets the current month.
     * @param month Month value in the range 1-12.
     */
    void setMonth(uint8_t month);
    /**
     * @brief Sets the current year value.
     * @param year Year value in the range 0-99.
     */
    void setYear(uint8_t year);
    /**
     * @brief Sets the current date without changing the weekday.
     * @param day Day value in the range 1-31.
     * @param month Month value in the range 1-12.
     * @param year Year value in the range 0-99.
     */
    void setDate(uint8_t day, uint8_t month, uint8_t year);
    /**
     * @brief Sets the current weekday and date.
     * @param weekDay Weekday value in the range 1-7 (Monday is 1).
     * @param day Day value in the range 1-31.
     * @param month Month value in the range 1-12.
     * @param year Year value in the range 0-99.
     */
    void setDate(uint8_t weekDay, uint8_t day, uint8_t month, uint8_t year);

    /**
     * @brief Sets the alarm subsecond value in milliseconds.
     * @param subSeconds Subsecond value; 0-999 in BCD/MIX mode.
     * @param name Alarm to configure.
     */
    void setAlarmSubSeconds(uint32_t subSeconds, Alarm name = ALARM_A);
    /**
     * @brief Sets the alarm seconds value.
     * @param seconds Seconds value in the range 0-59.
     * @param name Alarm to configure.
     */
    void setAlarmSeconds(uint8_t seconds, Alarm name = ALARM_A);
    /**
     * @brief Sets the alarm minutes value.
     * @param minutes Minutes value in the range 0-59.
     * @param name Alarm to configure.
     */
    void setAlarmMinutes(uint8_t minutes, Alarm name = ALARM_A);
    /**
     * @brief Sets the alarm hours value.
     * @param hours Hour value.
     * @param name Alarm to configure.
     */
    void setAlarmHours(uint8_t hours, Alarm name);
    /**
     * @brief Sets the alarm hours value and optional AM/PM period.
     * @param hours Hour value.
     * @param period AM or PM when using 12-hour format.
     * @param name Alarm to configure.
     */
    void setAlarmHours(uint8_t hours, AM_PM period = AM, Alarm name = ALARM_A);
    /**
     * @brief Sets an alarm using a subsecond value.
     * @param subSeconds Subsecond value in milliseconds.
     * @param name Alarm to configure.
     */
    void setAlarmTime(uint32_t subSeconds, Alarm name = ALARM_A);
    /**
     * @brief Sets an alarm time without a subsecond value.
     * @param hours Hour value.
     * @param minutes Minute value.
     * @param seconds Second value.
     * @param name Alarm to configure.
     */
    void setAlarmTime(uint8_t hours, uint8_t minutes, uint8_t seconds, Alarm name);
    /**
     * @brief Sets an alarm time and subsecond value.
     * @param hours Hour value.
     * @param minutes Minute value.
     * @param seconds Second value.
     * @param subSeconds Subsecond value in milliseconds.
     * @param name Alarm to configure.
     */
    void setAlarmTime(uint8_t hours, uint8_t minutes, uint8_t seconds, uint32_t subSeconds, Alarm name);
    /**
     * @brief Sets an alarm time.
     * @param hours Hour value.
     * @param minutes Minute value.
     * @param seconds Second value.
     * @param subSeconds Subsecond value in milliseconds.
     * @param period AM or PM when using 12-hour format.
     * @param name Alarm to configure.
     */
    void setAlarmTime(uint8_t hours, uint8_t minutes, uint8_t seconds, uint32_t subSeconds = 0, AM_PM period = AM, Alarm name = ALARM_A);

    /**
     * @brief Sets the alarm day of the month.
     * @param day Day value in the range 1-31.
     * @param name Alarm to configure.
     */
    void setAlarmDay(uint8_t day, Alarm name = ALARM_A);

    // Kept for compatibility with Arduino RTCZero library.
    /**
     * @brief Compatibility method; the month is ignored by STM32 RTC alarms.
     * @param month Ignored.
     */
    void setAlarmMonth(uint8_t month);
    /**
     * @brief Compatibility method; the year is ignored by STM32 RTC alarms.
     * @param year Ignored.
     */
    void setAlarmYear(uint8_t year);
    /**
     * @brief Sets the alarm day; the month and year are ignored.
     * @param day Day value in the range 1-31.
     * @param month Ignored.
     * @param year Ignored.
     * @param name Alarm to configure.
     */
    void setAlarmDate(uint8_t day, uint8_t month, uint8_t year, Alarm name = ALARM_A);

    /* Epoch Functions */

    /**
     * @brief Returns the current Unix epoch time.
     * @param subSeconds Optional pointer receiving the subsecond value in milliseconds.
     * @return Current epoch time.
     */
    time_t getEpoch(uint32_t *subSeconds = nullptr);
    /**
     * @brief Returns the current time as seconds since the Y2K epoch.
     * @return Seconds since 2000-01-01 00:00:00.
     */
    time_t getY2kEpoch(void);
    /**
     * @brief Sets the RTC from a Unix epoch timestamp.
     * @param ts Epoch timestamp.
     * @param subSeconds Subsecond value in milliseconds.
     */
    void setEpoch(time_t ts, uint32_t subSeconds = 0);
    /**
     * @brief Sets the RTC from seconds since the Y2K epoch.
     * @param ts Seconds since 2000-01-01 00:00:00.
     */
    void setY2kEpoch(time_t ts);
    /**
     * @brief Returns the configured alarm's epoch timestamp.
     * @param name Alarm to read.
     * @return Alarm time as an epoch timestamp.
     */
    time_t getAlarmEpoch(Alarm name);
    /**
     * @brief Returns the configured alarm's epoch timestamp.
     * @param subSeconds Optional pointer receiving the subsecond value in milliseconds.
     * @param name Alarm to read.
     * @return Alarm epoch timestamp.
     */
    time_t getAlarmEpoch(uint32_t *subSeconds = nullptr, Alarm name = ALARM_A);
    /**
     * @brief Configures an alarm from an epoch timestamp.
     * @param ts Epoch timestamp.
     * @param match Fields that must match when the alarm fires.
     * @param name Alarm to configure.
     */
    void setAlarmEpoch(time_t ts, Alarm_Match match, Alarm name);
    /**
     * @brief Configures an alarm from an epoch timestamp.
     * @param ts Epoch timestamp.
     * @param match Fields that must match when the alarm fires.
     * @param subSeconds Subsecond value in milliseconds.
     * @param name Alarm to configure.
     */
    void setAlarmEpoch(time_t ts, Alarm_Match match = MATCH_DHHMMSS, uint32_t subSeconds = 0, Alarm name = ALARM_A);

    /**
     * @brief Reports whether the RTC peripheral is configured.
     * @return True if the RTC is configured; otherwise false.
     */
    bool isConfigured(void)
    {
      return RTC_IsConfigured();
    }
    /**
     * @brief Reports whether the current hour format is 24-hour.
     * @return True for 24-hour format; otherwise false.
     */
    bool isFormat_24hour(void)
    {
      return (_format == HOUR_24);
    }
    /**
     * @brief Reports whether the selected alarm is enabled.
     * @param name Alarm to check.
     * @return True if the alarm is enabled; otherwise false.
     */
    bool isAlarmEnabled(Alarm name = ALARM_A);
    /**
     * @brief Reports whether the library has set the current time.
     * @return True if the library has set the time; otherwise false.
     */
    bool isTimeSet(void)
    {
      return _timeSet;
    }

    friend class STM32LowPower;

  private:
    STM32RTC(void): _mode(MODE_BCD), _clockSource(LSI_CLOCK)
    {
      setClockSource(_clockSource);
    }

    static bool _timeSet;

    Hour_Format _format;
    Binary_Mode _mode;
    AM_PM       _hoursPeriod;
    uint8_t     _hours;
    uint8_t     _minutes;
    uint8_t     _seconds;
    uint32_t    _subSeconds;
    uint8_t     _year;
    uint8_t     _month;
    uint8_t     _day;
    uint8_t     _wday;

    /* ALARM A */
    uint8_t     _alarmDay;
    uint8_t     _alarmHours;
    uint8_t     _alarmMinutes;
    uint8_t     _alarmSeconds;
    uint32_t    _alarmSubSeconds;
    AM_PM       _alarmPeriod;
    Alarm_Match _alarmMatch;

#if defined(ALARM_B_AVAILABLE)
    /* ALARM B */
    uint8_t     _alarmBDay;
    uint8_t     _alarmBHours;
    uint8_t     _alarmBMinutes;
    uint8_t     _alarmBSeconds;
    uint32_t    _alarmBSubSeconds;
    AM_PM       _alarmBPeriod;
    Alarm_Match _alarmBMatch;
#endif

    Source_Clock _clockSource;

    void configForLowPower(Source_Clock source);

    void syncTime(void);
    void syncDate(void);
    void syncAlarmTime(Alarm name = ALARM_A);

};

#endif // __STM32_RTC_H
