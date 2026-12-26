SOURCES = $(wildcard */*.f */*.f90)

OPTIONS = -no-include -openmp-target

# standalone.1.f90 is not valid (IF without a statement); the others use directives and clauses which are
# not supported : declare variant, declare mapper, declare reduction, allocators, order...
REJECTED = \
  data_environment/udr.1.f90 \
  data_environment/udr.2.f90 \
  data_environment/udr.3.f90 \
  data_environment/udr.4.f90 \
  devices/declare_target.7.f90 \
  devices/target_mapper.1.f90 \
  devices/target_mapper.2.f90 \
  devices/target_mapper.3.f90 \
  devices/target_ptr_map.5.f90 \
  devices/target_update.3.f90 \
  memory_model/allocators.1.f90 \
  memory_model/allocators.2.f90 \
  memory_model/allocators.3.f90 \
  memory_model/allocators.4.f90 \
  memory_model/allocators.5.f90 \
  memory_model/allocators.6.f90 \
  program_control/declare_variant.1.f90 \
  program_control/declare_variant.2.f90 \
  program_control/reproducible.1.f90 \
  program_control/reproducible.2.f90 \
  program_control/selector_scoring.1.f90 \
  program_control/selector_scoring.2.f90 \
  program_control/standalone.1.f90

include ../compare.mk
