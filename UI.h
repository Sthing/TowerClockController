typedef enum {
	UI_SCENE_NONE,
	UI_SCENE_BOOT,
	UI_SCENE_DEFAULT,
	UI_SCENE_SET_HANDS,
} ui_scene_index;

struct ui_scene {
	const char *name;							  // Name of scene
	void (*render)(struct ui_scene *scene);	// Function that displays the scene on the LED
	bool (*handleUI)(struct ui_scene *scene);	// Function that handles the UI for the scene. Returns true if activity was detected.
  unsigned long revertAfter;      // If set, revert to scene revertIndex after this number of ms inactivity.
  ui_scene_index revertIndex;     // If set, revert to this scene after xxx ms of inactivity.
	// Below here status variables updated by the UI engine
	bool needsRedrawing;						// True when the display needs to be redrawn
  unsigned long updateMillis;     // Time when last activity was detected.

};
