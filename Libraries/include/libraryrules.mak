#
# Common rules for the libraries
#

#
# Automatic stuff, should not be changed:
#
SOURCES = $(OBJS:$O=.cpp)
DEPENDS = $(OBJS:$O=.dd)

#
# rules:
#
$(LIBRARY)$A: $(OBJS)
ifdef PRELINK
	$(PRELINK) $^
endif
	$(AR) crs $@ $^

debug:
	$(MAKE) "CXXDEBUG=-g -DDEBUG" all

clean:
	-rm -rf $(OBJS) $(DEPENDS) $(LIBRARY)$A $(LIBRARY)$D *~

distclean:
	-$(MAKE) clean
	-rm -f config.cache config.status config.log Makefile

#
# Automatic targets and rules:
#
%$O: %.cpp
	$(CXX) -c $(CXXFLAGS) $< -o $@

# Cleaning must not create the dependency files first
ifeq (,$(filter clean distclean,$(MAKECMDGOALS)))
%.dd: %.cpp
	@$(SHELL) -ec '$(CXX) -MM -MP -MT "$*.o" -MF $@ $(CXXFLAGS) $<; \
	[ -s $@ ] || rm -f $@'

%.dd: %.c
	@$(SHELL) -ec '$(CC) -MM -MP -MT "$*.o" -MF $@ $(CFLAGS) $<; \
	[ -s $@ ] || rm -f $@'
endif

