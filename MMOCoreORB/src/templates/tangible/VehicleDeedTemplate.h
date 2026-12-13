/*
 * VehicleDeedTemplate.h
 *
 *  Created on: Oct 4, 2010
 *      Author: kyle
 */

#ifndef VEHICLEDEEDTEMPLATE_H_
#define VEHICLEDEEDTEMPLATE_H_

#include "templates/tangible/DeedTemplate.h"

class VehicleDeedTemplate : public DeedTemplate {
private:
	String controlDeviceObjectTemplate;

public:
	VehicleDeedTemplate() {

	}

	~VehicleDeedTemplate() {

	}

	void readObject(LuaObject* templateData) {
		DeedTemplate::readObject(templateData);

		controlDeviceObjectTemplate = templateData->getStringField("controlDeviceObjectTemplate");

		// All non-creature mount deeds share this template class. Raise only the
		// crafting ceiling; retain minima, resource weights and higher ceilings.
		// Fixed-stat deeds without this property use VehicleDeed's default.
		for (int i = 0; i < experimentalSubGroupTitles->size() && i < experimentalMax->size(); ++i) {
			if (experimentalSubGroupTitles->get(i) == "hit_points" &&
					experimentalMax->get(i) < 25000.f)
				experimentalMax->set(i, 25000.f);
		}
    }

	String getControlDeviceObjectTemplate()
	{
		return controlDeviceObjectTemplate;
	}
};


#endif /* VEHICLEDEEDTEMPLATE_H_ */
