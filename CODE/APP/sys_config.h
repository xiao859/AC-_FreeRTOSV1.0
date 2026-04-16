#ifndef __SYS_CONFIG_H
#define __SYS_CONFIG_H


#define PWM_12V_PLUSE_VALUE 1000
#define PWM_7KW_PLUSE_VALUE 533

// #define TEST_TOKEN

#define PROJECT_PRD         1    //0 测试环境 1 生产环境
#define PROJECT_TYPE        1    //0  单机版 1 4g版       
#define PROJECT_NAME        "chuangwei"
#define PROJECT_VERSION     "1.0.21"

//{0x41,0x00,0x74,0x19,0x62,0x35,0x32} test_token
#ifdef  TEST_TOKEN
#define TOKEN               {0x41,0x00,0x74,0x19,0x62,0x35,0x32} //生产100台66006166364967 
#else
#define TOKEN               {0x66, 0x00, 0x61, 0x66, 0x36, 0x49, 0x67} //生产100台66006166364967 
#endif
#define HARDWARE_CONFIG     1     //0 减配 1 满配

#define PROJECT_FULL_NAME   PROJECT_NAME "_v" PROJECT_VERSION

#endif

