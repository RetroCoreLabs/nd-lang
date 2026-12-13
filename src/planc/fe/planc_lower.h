/*
 * planc_lower.h - the step from the front end to the intermediate form. Kept apart from
 * planc.h because only the compiler driver needs it: the linter and the language server
 * never lower.
 */
#ifndef PLANC_LOWER_H
#define PLANC_LOWER_H

#include "planc.h"
#include "../ir/ir.h"

/**
 * @brief Turns an analysed source into the intermediate form.
 *
 * @param res The result of planc_analyse(); a message may be added to it.
 * @return The unit, owned by the result and freed with it. NULL if the source has an error,
 *         or uses a construct that is not compiled yet - in that case a diagnostic naming
 *         the construct has been added to the result (id PLANC_D_NOT_SUPPORTED_YET).
 */
const ir_unit *planc_lower(planc_result *res);

#endif /* PLANC_LOWER_H */
