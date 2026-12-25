#
# General rules, common to all plugins...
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

$(LIBRARY)$D: $(OBJS) 
	$(CXX) -shared -o $@ $^ $(SO_LDFLAGS)

install: all
	$(INSTALL) -d $(LIBDIR)/Plug-ins
	$(INSTALL) $(LIBRARY)$D $(LIBDIR)/Plug-ins/
	if [ -n "$(STRIP)" ]; then $(STRIP) $(LIBDIR)/Plug-ins/$(LIBRARY)$D; else true; fi

uninstall:
	rm -f $(LIBDIR)/Plug-ins/$(LIBRARY)$D
	-rmdir $(LIBDIR)/Plug-ins 2>/dev/null

clean:
	-rm -rf $(OBJS) $(DEPENDS) $(LIBRARY)$A $(LIBRARY)$D *~

distclean:
	-$(MAKE) clean
	-rm -f config.cache config.status config.log Makefile

PluginDLLmain$O: ../Common/PluginDLLmain.cpp sources/PluginDLLmain.h
	$(CXX) -c $(CXXFLAGS) $< -o $@

#
# Automatic targets and rules:
#
%$O: %.cpp
	$(CXX) -c $(CXXFLAGS) $< -o $@

%_plugin$O: %.cpp
	$(CXX) -c $(CXXFLAGS) $< -o $@

%$O: %.c
	$(CC) -c $(CFLAGS) $< -o $@

%_plugin$O: %.c
	$(CC) -c $(CFLAGS) $< -o $@

# Cleaning must not create the dependency files first
ifeq (,$(filter clean distclean,$(MAKECMDGOALS)))
%.dd: %.cpp
	@$(SHELL) -ec '$(CXX) -MM -MP -MT "$*.o" -MF $@ $(CXXFLAGS) $<; \
	[ -s $@ ] || rm -f $@'

%.dd: %.c
	@$(SHELL) -ec '$(CC) -MM -MP -MT "$*.o" -MF $@ $(CFLAGS) $<; \
	[ -s $@ ] || rm -f $@'

%_plugin.dd: %.cpp
	@$(SHELL) -ec '$(CXX) -MM -MP -MT "$*_plugin.o" -MF $@ $(CXXFLAGS) $<; \
	[ -s $@ ] || rm -f $@'

%_plugin.dd: %.c
	@$(SHELL) -ec '$(CC) -MM -MP -MT "$*_plugin.o" -MF $@ $(CFLAGS) $<; \
	[ -s $@ ] || rm -f $@'
endif
