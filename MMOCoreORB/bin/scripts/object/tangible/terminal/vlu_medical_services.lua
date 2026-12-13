-- Dedicated public service using the stock skill-terminal client appearance.
object_tangible_terminal_vlu_medical_services = object_tangible_terminal_shared_terminal_skill:new {
    customName = "Dereth Medical Services",
    objectMenuComponent = "VluMedicalServicesMenuComponent",
}
ObjectTemplates:addTemplate(object_tangible_terminal_vlu_medical_services,
    "object/tangible/terminal/vlu_medical_services.iff")
