# `<meta>` coverage by the tasks

205 of 260 names are used by at least one reference solution or hidden check.

## Not exercised

`add_const`, `add_cv`, `add_lvalue_reference`, `add_rvalue_reference`, `add_volatile`, `addressof`, `apply_result`, `common_reference`, `current_class`, `current_namespace`, `designating_class`, `display_string_of`, `has_inaccessible_bases`, `has_inaccessible_nonstatic_data_members`, `has_linkage`, `is_annotation`, `is_applicable_type`, `is_arithmetic_type`, `is_assignable_type`, `is_assignment`, `is_class_member`, `is_compound_type`, `is_fundamental_type`, `is_implicit_lifetime_type`, `is_invocable_r_type`, `is_namespace_member`, `is_nothrow_applicable_type`, `is_nothrow_assignable_type`, `is_nothrow_constructible_type`, `is_nothrow_convertible_type`, `is_nothrow_invocable_type`, `is_nothrow_swappable_with_type`, `is_pointer_interconvertible_base_of_type`, `is_private`, `is_scalar_type`, `is_swappable_with_type`, `is_trivially_assignable_type`, `is_trivially_constructible_type`, `is_trivially_copy_assignable_type`, `is_trivially_copy_constructible_type`, `is_trivially_default_constructible_type`, `is_trivially_destructible_type`, `is_trivially_move_assignable_type`, `is_trivially_move_constructible_type`, `is_unsigned_type`, `make_signed`, `make_unsigned`, `member_offset`, `reference_constructs_from_temporary`, `reference_converts_from_temporary`, `reflect_constant_string`, `remove_volatile`, `u8display_string_of`, `u8symbol_of`, `unwrap_ref_decay`

## Exercised

| name | tasks |
|---|---|
| `access_context` | 01 04 05 06 08 09 10 11 13 14 15 |
| `add_pointer` | 12 |
| `alignment_of` | 09 10 |
| `annotations_of` | 11 |
| `annotations_of_with_type` | 11 |
| `bases_of` | 04 10 11 13 15 |
| `bit_size_of` | 09 10 |
| `c_str` | 11 |
| `can_substitute` | 07 12 |
| `common_type` | 12 |
| `constant_of` | 08 11 |
| `current` | 04 13 14 |
| `current_function` | 06 |
| `data_member_options` | 09 |
| `data_member_spec` | 09 13 14 |
| `dealias` | 01 06 07 09 11 12 13 15 |
| `decay` | 06 |
| `define_aggregate` | 09 14 |
| `define_static_array` | 03 04 05 06 08 09 11 15 |
| `define_static_object` | 08 |
| `define_static_string` | 05 06 08 11 13 14 15 |
| `enumerators_of` | 03 08 11 14 15 |
| `exception` | 13 14 |
| `extent` | 12 |
| `extract` | 03 07 08 11 14 15 |
| `from` | 05 06 11 14 |
| `has_automatic_storage_duration` | 13 |
| `has_c_language_linkage` | 13 |
| `has_default_argument` | 06 |
| `has_default_member_initializer` | 04 14 |
| `has_external_linkage` | 13 |
| `has_identifier` | 01 03 04 06 09 10 11 13 14 |
| `has_inaccessible_subobjects` | 04 |
| `has_internal_linkage` | 13 |
| `has_module_linkage` | 13 |
| `has_parent` | 13 |
| `has_static_storage_duration` | 13 |
| `has_template_arguments` | 04 06 07 11 12 13 15 |
| `has_thread_storage_duration` | 13 |
| `has_unique_object_representations` | 12 |
| `has_virtual_destructor` | 12 |
| `identifier_of` | 01 03 04 05 06 08 09 10 11 12 13 14 15 |
| `info` | 01 02 04 05 06 07 08 09 10 11 12 13 14 15 |
| `invoke_result` | 12 |
| `is_abstract_type` | 05 12 |
| `is_accessible` | 04 |
| `is_aggregate_type` | 12 |
| `is_alias_template` | 01 07 13 |
| `is_array_type` | 12 |
| `is_base` | 13 |
| `is_base_of_type` | 12 |
| `is_bit_field` | 01 04 09 10 13 14 |
| `is_bounded_array_type` | 12 |
| `is_class_template` | 01 07 13 |
| `is_class_type` | 10 11 12 13 |
| `is_complete_type` | 09 14 |
| `is_concept` | 01 07 13 |
| `is_const` | 04 05 06 14 |
| `is_const_type` | 06 12 |
| `is_constructible_type` | 12 |
| `is_constructor` | 01 05 06 13 |
| `is_constructor_template` | 05 13 |
| `is_conversion_function` | 01 05 13 |
| `is_conversion_function_template` | 05 13 |
| `is_convertible_type` | 12 |
| `is_copy_assignable_type` | 12 |
| `is_copy_assignment` | 05 |
| `is_copy_constructible_type` | 12 |
| `is_copy_constructor` | 01 05 06 |
| `is_data_member_spec` | 09 13 |
| `is_default_constructible_type` | 12 |
| `is_default_constructor` | 01 05 06 |
| `is_defaulted` | 05 |
| `is_deleted` | 05 06 |
| `is_destructible_type` | 12 |
| `is_destructor` | 01 05 13 |
| `is_empty_type` | 10 12 |
| `is_enum_type` | 11 12 13 15 |
| `is_enumerable_type` | 03 |
| `is_enumerator` | 01 08 13 |
| `is_explicit` | 05 06 |
| `is_explicit_object_parameter` | 06 |
| `is_final` | 05 |
| `is_final_type` | 12 |
| `is_floating_point_type` | 12 |
| `is_function` | 01 05 06 07 08 11 13 |
| `is_function_parameter` | 13 |
| `is_function_template` | 01 05 07 13 |
| `is_function_type` | 01 12 |
| `is_integral_type` | 07 12 15 |
| `is_invocable_type` | 12 |
| `is_layout_compatible_type` | 12 |
| `is_literal_operator` | 05 06 |
| `is_literal_operator_template` | 05 |
| `is_lvalue_reference_qualified` | 05 |
| `is_lvalue_reference_type` | 06 12 |
| `is_member_function_pointer_type` | 12 |
| `is_member_object_pointer_type` | 12 |
| `is_member_pointer_type` | 12 |
| `is_move_assignable_type` | 12 |
| `is_move_assignment` | 05 |
| `is_move_constructible_type` | 12 |
| `is_move_constructor` | 01 05 |
| `is_mutable_member` | 04 14 |
| `is_namespace` | 13 |
| `is_namespace_alias` | 01 13 |
| `is_noexcept` | 05 06 |
| `is_nonstatic_data_member` | 09 10 13 |
| `is_nothrow_copy_assignable_type` | 12 |
| `is_nothrow_copy_constructible_type` | 12 |
| `is_nothrow_default_constructible_type` | 12 |
| `is_nothrow_destructible_type` | 12 |
| `is_nothrow_invocable_r_type` | 12 |
| `is_nothrow_move_assignable_type` | 12 |
| `is_nothrow_move_constructible_type` | 12 |
| `is_nothrow_swappable_type` | 12 |
| `is_null_pointer_type` | 12 |
| `is_object` | 07 08 13 |
| `is_object_type` | 12 |
| `is_operator_function` | 05 13 |
| `is_operator_function_template` | 05 13 |
| `is_override` | 05 |
| `is_pointer_type` | 06 12 14 |
| `is_polymorphic_type` | 05 12 |
| `is_protected` | 04 |
| `is_public` | 04 08 14 |
| `is_pure_virtual` | 05 |
| `is_reference_type` | 04 12 |
| `is_reflection_type` | 12 |
| `is_rvalue_reference_qualified` | 05 |
| `is_rvalue_reference_type` | 06 12 |
| `is_same_type` | 06 12 |
| `is_scoped_enum_type` | 12 13 |
| `is_signed_type` | 12 15 |
| `is_special_member_function` | 06 08 |
| `is_standard_layout_type` | 12 |
| `is_static_member` | 05 06 08 |
| `is_string_literal` | 08 |
| `is_structural_type` | 12 |
| `is_structured_binding` | 13 |
| `is_swappable_type` | 12 |
| `is_template` | 07 |
| `is_trivially_copyable_type` | 12 |
| `is_type` | 06 07 08 12 13 |
| `is_type_alias` | 01 13 |
| `is_unbounded_array_type` | 12 |
| `is_union_type` | 12 13 |
| `is_user_declared` | 05 |
| `is_user_provided` | 05 |
| `is_value` | 07 08 13 |
| `is_vararg_function` | 06 |
| `is_variable` | 01 06 08 13 |
| `is_variable_template` | 01 07 13 |
| `is_virtual` | 04 05 10 |
| `is_virtual_base_of_type` | 12 |
| `is_void_type` | 12 |
| `is_volatile` | 05 |
| `is_volatile_type` | 12 |
| `members_of` | 01 04 05 06 08 09 10 13 14 |
| `nonstatic_data_members_of` | 04 08 09 10 11 14 15 |
| `object_of` | 08 |
| `offset_of` | 09 10 14 |
| `operator_of` | 05 13 |
| `operators` | 05 |
| `parameters_of` | 01 06 11 13 |
| `parent_of` | 13 14 |
| `rank` | 01 07 08 12 |
| `reflect_constant` | 02 07 08 12 13 14 |
| `reflect_constant_array` | 08 |
| `reflect_function` | 01 06 08 |
| `reflect_object` | 07 08 13 |
| `remove_all_extents` | 12 |
| `remove_const` | 06 11 |
| `remove_cv` | 12 15 |
| `remove_cvref` | 12 |
| `remove_extent` | 12 |
| `remove_pointer` | 06 12 |
| `remove_reference` | 06 10 12 |
| `return_type_of` | 01 06 |
| `scope` | 01 06 13 |
| `size_of` | 07 09 10 12 14 15 |
| `source_location_of` | 13 |
| `static_data_members_of` | 04 |
| `subobjects_of` | 10 |
| `substitute` | 02 06 07 08 09 12 14 |
| `symbol_of` | 05 13 |
| `template_arguments_of` | 07 08 15 |
| `template_of` | 04 06 07 11 12 13 14 15 |
| `total_bits` | 09 10 |
| `tuple_element` | 12 |
| `tuple_size` | 12 |
| `type_of` | 01 04 06 07 08 09 10 11 13 14 15 |
| `type_order` | 12 |
| `u8identifier_of` | 13 |
| `u8what` | 14 |
| `unchecked` | 01 04 05 06 08 09 10 11 13 14 15 |
| `underlying_type` | 12 |
| `unprivileged` | 04 06 |
| `unwrap_reference` | 12 |
| `variable_of` | 06 |
| `variant_alternative` | 12 |
| `variant_size` | 12 |
| `via` | 01 04 11 |
| `what` | 04 06 13 14 |
| `where` | 11 13 14 |
