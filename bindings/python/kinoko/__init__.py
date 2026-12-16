# Everything is implemented in the compiled kinoko._kinoko module and re-exported here, so users
# write `import kinoko` and reach the submodules as kinoko.kart, kinoko.system and so on.
# The package docstring is the compiled module's, which documents how long game objects stay valid.

from ._kinoko import *  # noqa: F403
from ._kinoko import __doc__ as __doc__
from ._kinoko import field as field
from ._kinoko import host as host
from ._kinoko import item as item
from ._kinoko import kart as kart
from ._kinoko import system as system
