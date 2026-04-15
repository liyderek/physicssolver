# ----------------------------
# Makefile Options
# ----------------------------

NAME = PHYSICS
ICON = icon.png
DESCRIPTION = "physics solver"
COMPRESSED = NO

CFLAGS = -Wall -Wextra -Oz
CXXFLAGS = -Wall -Wextra -Oz

# ----------------------------

include $(shell cedev-config --makefile)
