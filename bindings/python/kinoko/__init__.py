# Everything is implemented in the compiled kinoko._kinoko module and re-exported here, so users
# write `import kinoko` and reach the submodules as kinoko.kart, kinoko.system and so on.
# The package docstring is the compiled module's, which documents how long game objects stay valid.
#
# The imports are absolute so editors can resolve them from this source copy too: _kinoko only
# exists in the build directory's copy of the package.

from kinoko._kinoko import *  # noqa: F403
from kinoko._kinoko import __doc__ as __doc__
from kinoko._kinoko import field as field
from kinoko._kinoko import host as host
from kinoko._kinoko import item as item
from kinoko._kinoko import kart as kart
from kinoko._kinoko import system as system
