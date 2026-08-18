/*
* Copyright 2024 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/


/*********************
 *      INCLUDES
 *********************/
#include <stdio.h>
#include "lvgl.h"
#include "custom.h"
#include "camera_app.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *  STATIC VARIABLES
 **********************/

/**
 * Initialize the i.MX6ULL industrial image acquisition application.
 */

void custom_init(lv_ui *ui)
{
    /* Add your codes here */
    camera_app_init(ui);
}

void custom_init_with_config(lv_ui *ui, const app_config_t *cfg)
{
    /* Add your codes here */
    camera_app_init_with_config(ui, cfg);
}

void custom_deinit(void)
{
    camera_app_deinit();
}
