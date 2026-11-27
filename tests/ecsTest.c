#include <justLibrary.h>
#include <kernel/ecs/world.h>
#include <stddef.h>

JustTestResult ecsWorldStarts(void)
{
  ecsInit();
  return JUST_TEST_PASS;
}

JustTestResult ecsWorldStops(void)
{
  ecsInit();
  ecsShutdown();
  return JUST_TEST_PASS;
}

JustTestResult ecsWorldCrashes(void)
{
  JUST_LOG_WARNING("[TEST] : This test should crash");
  ecsInit();
  ecsInit();

  return JUST_TEST_FAIL;
}

JustTestResult ecsComponentRegisterWorks(void)
{
  ecsInit();

  ComponentID id = ecsRegisterComponent(4);
  bool        ok = ecsIsComponentValid(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_TRUE(ok);
  return JUST_TEST_PASS;
}

JustTestResult ecsComponentRegisterMacroWorks(void)
{
  ecsInit();

  ComponentID id = ECS_REGISTER_COMPONENT(int);
  bool        ok = ecsIsComponentValid(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_TRUE(ok);
  return JUST_TEST_PASS;
}

JustTestResult ecsComponentRegisterFailsForZeroSize(void)
{
  ecsInit();

  ComponentID id = ecsRegisterComponent(0);
  bool        ok = ecsIsComponentValid(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_FALSE(ok);
  return JUST_TEST_PASS;
}

JustTestResult ecsComponentRegisterAfterSizeMaxFails(void)
{
  ecsInit();

  for (size_t i = 1; i < SIZE_MAX; ++i)
  {
    ecsRegisterComponent(i);
  }
  ComponentID id = ecsRegisterComponent(1);
  bool        ok = ecsIsComponentValid(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_FALSE(ok);
  return JUST_TEST_PASS;
}

JustTestResult ecsRegisterArchetypeWorks(void)
{
  ecsInit();

  ComponentID compIds[2];
  compIds[0] = ecsRegisterComponent(4);
  compIds[1] = ecsRegisterComponent(8);

  ArchetypeID id = ecsRegisterArchetype(2, compIds);
  bool        ok = ecsIsArchetypeValid(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_TRUE(ok);
  return JUST_TEST_PASS;
}

JustTestResult ecsRegisterDuplicateArchetypeFails(void)
{
  ecsInit();

  ComponentID compIds[2];
  compIds[0] = ecsRegisterComponent(4);
  compIds[1] = ecsRegisterComponent(8);

  ArchetypeID id = ecsRegisterArchetype(2, compIds);
              id = ecsRegisterArchetype(2, compIds);
  bool        ok = ecsIsArchetypeValid(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_TRUE(ok);
  return JUST_TEST_PASS;
}

JustTestResult ecsCreateEntityWorks(void)
{
  ecsInit();

  ComponentID compIds[2];
  compIds[0] = ecsRegisterComponent(4);
  compIds[1] = ecsRegisterComponent(8);

  ArchetypeID archId  = ecsRegisterArchetype(2, compIds);
  EntityID    id      = ecsCreateEntity(archId);
  bool        ok      = ecsIsEntityValid(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_TRUE(ok);
  return JUST_TEST_PASS;
}

JustTestResult ecsGetEntityArchetypeWorks(void)
{
  ecsInit();

  ComponentID compIds[2];
  compIds[0] = ecsRegisterComponent(4);
  compIds[1] = ecsRegisterComponent(8);

  ArchetypeID archId  = ecsRegisterArchetype(2, compIds);
  EntityID    id      = ecsCreateEntity(archId);
  ArchetypeID archId2 = ecsGetEntityArchetype(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE(archId, archId2);
  return JUST_TEST_PASS;
}

JustTestResult ecsEntityArchetypeChanges(void)
{
  ecsInit();

  ComponentID compIds[2];
  compIds[0] = ecsRegisterComponent(4);
  compIds[1] = ecsRegisterComponent(8);

  ArchetypeID archId  = ecsRegisterArchetype(2, compIds);
  EntityID    id      = ecsCreateEntity(archId);
  ArchetypeID archId2 = ecsGetEntityArchetype(id);

  ecsShutdown();

  JUST_EXPECT_TO_BE_TRUE(archId == archId2);
  return JUST_TEST_PASS;
}


int main(void)
{
  justTestRegister(ecsWorldStarts, "The world should start smoothly", 0);
  justTestRegister(ecsWorldStops, "The world should stop smoothly", 1);
  justTestRegister(ecsWorldCrashes, "The world should crash", 2);
  justTestRegister(ecsComponentRegisterWorks, "Components can be registered", 3);
  justTestRegister(ecsComponentRegisterMacroWorks, "Components can be registered with a macro", 4);
  justTestRegister(ecsComponentRegisterFailsForZeroSize, "A component must have a non-zero size", 5);
  justTestRegister(ecsComponentRegisterAfterSizeMaxFails, "Only so many components can be registered", 6);
  justTestRegister(ecsRegisterArchetypeWorks, "Archetypes can be registerd", 7);
  justTestRegister(ecsRegisterDuplicateArchetypeFails, "Archetypes are unique", 8);
  justTestRegister(ecsCreateEntityWorks, "Entities can be created", 9);
  justTestRegister(ecsGetEntityArchetypeWorks, "Can find out archetypes of entities", 10);
  justTestRegister(ecsEntityArchetypeChanges, "Archetypes of entities can be changed", 11);

  justTestRunAll();
}
