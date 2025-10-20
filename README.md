This project contains an Unreal Engine 5 C++ plugin which aims to implement easy to access runtime settings for any game.

The plugin was initially meant to be for internal use only, hence why there's no public documentation, but the code will stay accessible to anybody.

Settings are loaded/saved as a SaveGame.


The plugin adds 3 critical components:

    - ExtendedGameSettingsSubsystem

        Contains all the logic to edit settings at runtime by code. 
        All of its main functions are exposed to blueprints.


    - DA_EgsControlPanel

        Data asset located in the plugin's content folder, under the Data folder.
        Users can toggle enabled settings and customize some of them directly from this asset.
        Disabled settings will automatically be removed from the WB_EGSMenu at runtime and their values won't be applied.


    - WB_EGSMenu
        
        The only widget that needs to be added to the viewport in order to let users customize the settings in-game.
	Once added to viewport the widget can be toggled on/off using its ToggleMenu function.
        Is is possible to bind events to the widget visibility changes to run them depending on its toggle state.


**Version**: Unreal Engine 5.4