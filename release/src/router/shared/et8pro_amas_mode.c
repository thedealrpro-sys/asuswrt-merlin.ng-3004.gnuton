/* Feature-mode declaration for the added ET8PRO model. This does not
 * replace hw_auth_check or any cryptographic authentication function.
 * Mode 3 is the existing router + node AiMesh mode; runtime interoperability
 * still requires hardware validation of this experimental port.
 */
#include <shared.h>
int getAmasSupportMode(void)
{
    return get_model() == MODEL_ET8PRO ? 3 : 0;
}
