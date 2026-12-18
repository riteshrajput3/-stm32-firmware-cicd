*** Settings ***
Suite Setup       Setup
Suite Teardown    Teardown
Test Setup        Reset Emulation
Test Teardown     Test Teardown
Resource          ${RENODEKEYWORDS}

*** Variables ***
${UART}                       sysbus.usart2
${LED}                        sysbus.gpioPortA.userLED
${SENSOR}                     sysbus.i2c1.tempSensor
${RESC}                       @${CURDIR}/../../renode/stm32f446re.resc

*** Keywords ***
Prepare Machine
    Execute Command           $bin=@${CURDIR}/../../build/arm/firmware.elf
    Execute Command           include ${RESC}
    Create Terminal Tester    ${UART}    defaultPauseEmulation=true
    Create Led Tester         ${LED}     defaultTimeout=5

*** Test Cases ***
Should Transition IDLE To SAMPLING And Log Normal Temperature
    Prepare Machine
    Execute Command           ${SENSOR} Temperature 25.0
    Start Emulation

    Wait For Line On Uart     \\[IDLE\\] Temperature monitor initialized
    Wait For Line On Uart     \\[SAMPLING\\] Entering sampling state
    Wait For Line On Uart     \\[SAMPLING\\] Temp: 25000 mC
    Assert Led State          False

Should Trigger ALERT And Toggle LED When Temperature Crosses Threshold
    Prepare Machine
    Execute Command           ${SENSOR} Temperature 25.0
    Start Emulation

    Wait For Line On Uart     \\[IDLE\\] Temperature monitor initialized
    Wait For Line On Uart     \\[SAMPLING\\] Entering sampling state
    Wait For Line On Uart     \\[SAMPLING\\] Temp: 25000 mC
    Assert Led State          False

    # Raise temperature above 30000 mC threshold
    Execute Command           ${SENSOR} Temperature 35.0
    Wait For Line On Uart     \\[ALERT\\] Temp: 35000 mC - threshold exceeded, LED ON
    Assert Led State          True

    # Subsequent alert ticks toggle LED
    Wait For Line On Uart     \\[ALERT\\] Temp: 35000 mC - active
    Assert Led State          False

    # Lower temperature below hysteresis clear threshold (28000 mC)
    Execute Command           ${SENSOR} Temperature 24.0
    Wait For Line On Uart     \\[SAMPLING\\] Temp: 24000 mC - alert cleared, LED OFF
    Assert Led State          False
