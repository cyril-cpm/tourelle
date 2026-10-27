
#include "esp_log.h"
#include "Settingator.h"
#include "CustomType.hpp"
#include "driver/gpio.h"
#include "Led.h"
#include "HP_ESP32Servo.h"
#include "STServo.h"

Settingator& STR = Settingator::GetInstance();

#define PWM_0_PIN GPIO_NUM_12
#define PWM_1_PIN GPIO_NUM_14
#define PWM_2_PIN GPIO_NUM_27

Servo pwm0(PWM_0_PIN, true);
Servo pwm1(PWM_1_PIN, true);
Servo pwm2(PWM_2_PIN, true);

STR_UInt8 shoot(0, "SHOOT");

TimerHandle_t shooting0Timer;
TimerHandle_t shooting1Timer;
TimerHandle_t shooting2Timer;


TimerHandle_t servoLogTimer;

bool shouldLogServo = false;

STServoHandler STS(26, 25, 1000000, UART_NUM_2);
STServo horServo(0x02);
STServo vertServo(0x01);

static void	SetServoDefaultAngle()
{
	STS.SyncWrite({ horServo, vertServo }, REG_MAX_ANGLE_LIMIT, (uint16_t)0);
	STS.SyncWrite({ horServo, vertServo }, REG_MIN_ANGLE_LIMIT, (uint16_t)0);
	STS.SyncWrite({ horServo, vertServo }, REG_RESPONSE_STATUS_LVL, (uint8_t)0);
}

STR_Bool 	mode(false, "MODE");
STR_Int32	horPos(0, "HOR_POS");
STR_Int32	horSpeed(0, "HOR_SPEED");
STR_Int32	vertPos(0, "VERT_POS");
STR_Int32	vertSpeed(0, "VERT_SPEED");

#define HID_0 GPIO_NUM_16
#define HID_1 GPIO_NUM_17

bool hid1Pressed = false;
bool hid0Pressed = false;

static void IRAM_ATTR buttonHandler(void* args)
{
	if (args)
		*((bool*)args) = true;
}

static void LogServoStuff()
{

		ESP_LOGI("main", "== == == == == == == == == == == == == == == == == == ==\
				== == == ==");

		auto targetPos = horServo.GetTargetPosition();
		ESP_LOGI("main", "targetPos\t\t%i\t%i\t0x%04X", targetPos, (int16_t)targetPos, targetPos);

		auto currentPos = horServo.GetPresentPosition();
		ESP_LOGI("main", "currentPos\t\t%i\t%i\t0x%04X",currentPos, (int16_t)currentPos, currentPos);
		ESP_LOGI("main", "OperationMode\t\t%i", horServo.GetOperationMode());

		auto minAngle = horServo.ReadMinAngleLimit();
		ESP_LOGI("main", "minAngle\t\t%i\t%i\t0x%04X", minAngle, (int16_t)minAngle, minAngle);

		auto maxAngle = horServo.ReadMaxAngleLimit();
		ESP_LOGI("main", "maxAngle\t\t%i\t%i\t0x%04X", maxAngle, (int16_t)maxAngle, maxAngle);

		auto runningSpeed = horServo.GetRunningSpeed();
		ESP_LOGI("main", "runningSpeed\t\t%i\t0x%04X", runningSpeed, runningSpeed);

		auto clockWise = horServo.GetClockWiseInsensitiveRegion();
		ESP_LOGI("main", "ClockWise\t\t%i\t0x%02X", clockWise, clockWise);

		auto counterClockWise = horServo.GetCounterClockWiseInsensitiveRegion();
		ESP_LOGI("main", "counterClock\t\t%i\t0x%02X", counterClockWise, counterClockWise);

		auto torqueSwitch = horServo.GetTorqueEnable();
		ESP_LOGI("main", "torque\t\t%i", torqueSwitch);

		auto id = horServo.GetID();
		ESP_LOGI("main", "id\t\t%i", id);


		targetPos = vertServo.GetTargetPosition();
		ESP_LOGI("main", "targetPos\t\t%i\t%i\t0x%04X", targetPos, (int16_t)targetPos, targetPos);

		currentPos = vertServo.GetPresentPosition();
		ESP_LOGI("main", "currentPos\t\t%i\t%i\t0x%04X",currentPos, (int16_t)currentPos, currentPos);
		ESP_LOGI("main", "OperationMode\t\t%i", vertServo.GetOperationMode());

		minAngle = vertServo.ReadMinAngleLimit();
		ESP_LOGI("main", "minAngle\t\t%i\t%i\t0x%04X", minAngle, (int16_t)minAngle, minAngle);

		maxAngle = vertServo.ReadMaxAngleLimit();
		ESP_LOGI("main", "maxAngle\t\t%i\t%i\t0x%04X", maxAngle, (int16_t)maxAngle, maxAngle);

		runningSpeed = vertServo.GetRunningSpeed();
		ESP_LOGI("main", "runningSpeed\t\t%i\t0x%04X", runningSpeed, runningSpeed);

		clockWise = vertServo.GetClockWiseInsensitiveRegion();
		ESP_LOGI("main", "ClockWise\t\t%i\t0x%02X", clockWise, clockWise);

		counterClockWise = vertServo.GetCounterClockWiseInsensitiveRegion();
		ESP_LOGI("main", "counterClock\t\t%i\t0x%02X", counterClockWise, counterClockWise);

		torqueSwitch = vertServo.GetTorqueEnable();
		ESP_LOGI("main", "torque\t\t%i", torqueSwitch);

		 id = vertServo.GetID();
		ESP_LOGI("main", "id\t\t%i", id);

		ESP_LOGI("main", "== == == == == == == == == == == == == == == == == == ==\
				== == == ==\n");
}

extern "C" void app_main(void)
{
	gpio_config_t pushButtonConfig = {
		.pin_bit_mask =
				(1ULL << HID_0) +
				(1ULL << HID_1),
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_DISABLE,
		.pull_down_en = GPIO_PULLDOWN_ENABLE,
		.intr_type = GPIO_INTR_DISABLE,
	};

	// ESP_ERROR_CHECK(gpio_config(&pushButtonConfig));
	//
	// ESP_ERROR_CHECK(gpio_install_isr_service(0));
	//
	// ESP_ERROR_CHECK(gpio_isr_handler_add(HID_0, buttonHandler, &hid0Pressed));
	// ESP_ERROR_CHECK(gpio_isr_handler_add(HID_1, buttonHandler, &hid1Pressed));
	//
	// ESP_ERROR_CHECK(gpio_set_intr_type(HID_0, GPIO_INTR_POSEDGE));
	// ESP_ERROR_CHECK(gpio_set_intr_type(HID_1, GPIO_INTR_POSEDGE));

	pwm0.begin();
	pwm1.begin();
	pwm2.begin();

	InitCores();
	STR.begin();

	shooting0Timer = xTimerCreate(
			"shooting0Timer",
			pdMS_TO_TICKS(1000),
			pdFALSE,
			nullptr,
			[](TimerHandle_t timer) {
				pwm0.write(0.0f);
			}
		);

	shooting1Timer = xTimerCreate(
			"shooting1Timer",
			pdMS_TO_TICKS(1000),
			pdFALSE,
			nullptr,
			[](TimerHandle_t timer) {
				pwm1.write(0.0f);
			}
		);

	shooting2Timer = xTimerCreate(
			"shooting2Timer",
			pdMS_TO_TICKS(1000),
			pdFALSE,
			nullptr,
			[](TimerHandle_t timer) {
				pwm2.write(0.0f);
			}
		);

	servoLogTimer = xTimerCreate(
			"servoLogTimer",
			pdMS_TO_TICKS(1500),
			pdTRUE,
			nullptr,
			[](TimerHandle_t timer) {
				shouldLogServo = true;
			}
		);

	// xTimerStart(servoLogTimer, 0);

	shoot.SetCallback([]() {
			if (shoot & 0b001)
			{
				pwm0.write(25.0f);
				xTimerStart(shooting0Timer, 0);
			}
			
			if (shoot & 0b010)
			{
				pwm1.write(25.0f);
				xTimerStart(shooting1Timer, 0);
			}

			if (shoot & 0b100)
			{
				pwm2.write(25.0f);
				xTimerStart(shooting2Timer, 0);
			}
		});

	STR.AddSetting(Setting::Trigger, nullptr, 0, "DEFAULT_ANGLE", []() {
			SetServoDefaultAngle();
		});

	mode.SetCallback([]() {
			STS.SyncWrite(
					{ vertServo, horServo },
					REG_OPERATION_MODE,
					(uint8_t)(mode ? 1 : 0)
				);

			// if (mode)
			// {
			// 	vertServo.SetOperationMode(1);
			// 	vTaskDelay(pdMS_TO_TICKS(10));
			// 	horServo.SetOperationMode(1);
			// }
			// else
			// {
			// 	vertServo.SetOperationMode(0);
			// 	vTaskDelay(pdMS_TO_TICKS(10));
			// 	horServo.SetOperationMode(0);
			// }
	});

	horPos.SetCallback([]() {
			horServo.SetTargetPosition(horPos);
		});

	horSpeed.SetCallback([]() {
			horServo.SetRunningSpeed(horSpeed);
		});

	vertPos.SetCallback([]() {
			vertServo.SetTargetPosition(vertPos);
		});

	vertSpeed.SetCallback([]() {
			vertServo.SetRunningSpeed(vertSpeed);
		});

	// vertServo.UnlockEPROM();
	// vertServo.SetID(0x02);
	// vertServo.LockEPROM();

	ESP_LOGI("MAIN", "TEST");
	while (true)
	{
		STR.Update();
		STS.Update();

		if (shouldLogServo)
		{
			shouldLogServo = false;
			LogServoStuff();
		}

		if (hid0Pressed)
		{
			hid0Pressed = false;
			ESP_LOGI("BUTTON", "HID_0");
		}
		if (hid1Pressed)
		{
			hid1Pressed = false;
			ESP_LOGI("BUTTON", "HID_1");
		}
	}
}

