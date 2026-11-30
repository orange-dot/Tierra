# tierra-gui: GTK 4 and libadwaita observer (Phase 5). Built when both are
# found, or as -Dgui=enabled|disabled says.
gtk = dependency('gtk4', version: '>=4.14', required: get_option('gui'))
adw = dependency('libadwaita-1', version: '>=1.5', required: get_option('gui'))
giounix = dependency('gio-unix-2.0', required: get_option('gui'))

if gtk.found() and adw.found() and giounix.found()
  executable('tierra-gui', ['main.c', 'model.c', 'views.c'],
    include_directories: include_directories('../tierra'),
    dependencies: [gtk, adw, giounix, cc.find_library('m')],
  )
endif
