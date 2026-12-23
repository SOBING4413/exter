#pragma once
#ifndef PICKUP_MONEY_CASE
#define PICKUP_MONEY_CASE 0xCE6FDD6B
#endif

void Online_Update_Loop();

// flags
extern bool To_Bank;
extern bool MoneyDrop;
extern bool GodMode;
extern bool NeverWanted;		// didefinisikan di Functions.cpp (satu definisi saja)
extern bool InfiniteAmmo;
extern bool VehicleGodMode;
extern bool SuperRun;
extern bool NoRagdoll;
extern bool InfiniteStamina;
extern bool ExplosiveAmmo;
extern bool FireAmmo;
extern bool NoRecoil;
extern bool Sv_NoClip;
extern bool PedRain;
extern bool VehicleRain;
extern bool ExplosionSpam;
extern bool SpinPlayer;
extern bool Ragdoll;
extern bool ExplosiveMelee;
extern bool MeleeGodMode;
extern bool AimbotFlag;
extern bool RapidFireFlag;
extern bool InfiniteRoll;
extern bool SilentAimFlag;
extern bool FireRain;
extern bool BlackHoleFlag;
extern bool AttractPedsFlag;
extern bool OrbitPedsFlag;
extern bool FreezeSelected;

extern float SuperRunSpeed;

// teleport
void TeleportToClient(int Client);
void TeleportToWaypoint();
void TeleportForward(float dist);

// defense/movement
void godMode(bool toggle);
void vehicleGodMode(bool toggle);
void neverWanted(bool toggle);
void superRun(bool toggle);
void noRagdoll(bool toggle);
void infiniteStamina(bool toggle);
void healPlayer();
void giveArmor();

// weapon
void infiniteAmmo(bool toggle);
void explosiveAmmo(bool toggle);
void fireAmmo(bool toggle);
void noRecoil(bool toggle);
void giveAllWeapons();

// vehicle
void fixVehicle();
void spawnVehicle(Hash model);
void boostVehicle();
void flipVehicle();
void deleteVehicle();
void vehicleRain();
void cleanVehicle();
void instantStopVehicle();

// troll
void pedRain();
void explosionSpam();
void explosionAtPlayer(int targetPlayer);
void carBoostLaunch();
void slapper(int targetPlayer);
void spinPlayer(bool toggle);
void ragdollPlayer(bool toggle);
void breakWindshield();
void launchPlayer();
void gravityGunOnPlayer(int targetPlayer);
void detachPlayer(int targetPlayer);
void clonePlayer();
void freezeAllVehicle(bool toggle);

// misc troll (dipakai Menu.cpp; sebelumnya hanya forward-declare di tengah Online.cpp)
void empBurst();
void fireworksPlayers();
void invertControls();
void shakeCam();
void sendToSky();
void pullFromSky();
void teleportAllToMe();
void drownAll();
void kickFromVehicle();
void popTires();

// aim
bool getAimTarget(Vector3* out, Entity* outPed, Entity* outVeh);
void silentAimLoop();

// posisi tersimpan
void savePosition();
void loadPosition();

// spawn
void spawnPed(Hash model);
void spawnObject(Hash model);

// noclip
void noClip(bool toggle);

// online stats
void setMoney(int amount);
void unlockAll();
void levelUpAll();

// money
void moneyDrop(bool toggle);

// RP Level
extern int Levels[8000];	// tabel XP per level (didefinisikan di akhir Online.cpp)
extern int RP_Value;
void Set_RP(int RP_Value);
