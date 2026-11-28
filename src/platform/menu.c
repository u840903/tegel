#include "platform/menu.h"

#include "platform/pd.h"

static Settings* target = NULL;
static PDMenuItem* sensitivity_item = NULL;

static const char* SENSITIVITY_OPTIONS[] = { "Low", "Mid", "High" };

static void on_sensitivity(void* userdata)
{
	(void)userdata;
	target->sensitivity = (uint8_t)pd->system->getMenuItemValue(sensitivity_item);
}

void menu_init(Settings* settings)
{
	target = settings;

	sensitivity_item = pd->system->addOptionsMenuItem("Sensitivity", SENSITIVITY_OPTIONS, 3,
	                                                  on_sensitivity, NULL);
	pd->system->setMenuItemValue(sensitivity_item, SENS_DEFAULT_INDEX);
	settings->sensitivity = SENS_DEFAULT_INDEX;
}
