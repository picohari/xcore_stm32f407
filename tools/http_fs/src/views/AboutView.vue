<template>
  <div class="about">
    <h1>Project Info</h1>
    <p>Here are some commands needed to fully adapt the project:<br><br></p>

    <div>
      <h3>Start OpenOCD (after compilation)</h3>
      <pre>
$ sudo src/./openocd -s tcl -f tcl/interface/stlink.cfg -f tcl/target/stm32f4x.cfg
      </pre>
    </div>

    <div>
      <h3>Connect with GDB and uplad firmware (minimal setup)</h3>
      <pre>
$ gdb-multiarch
      </pre>
<p>Then enter these commands:</p>
      <pre>
(gdb) target remote :3333
(gdb) file build/stm32f4-firmware.elf
(gdb) load
(gdb) monitor reset
      </pre>
    </div>

    <div>
      <h3>Create fonts for GUI</h3>
      <pre>
$ ./mcufont import_bdf HaxorMedium-12.bdf 
$ ./mcufont bwfont_export HaxorMedium-12.dat haxor_12.c
      </pre>
    </div>

    <div>
      <h3>Menu page generator</h3>
      <pre>
$ python generate_menus.py
      </pre>
    </div>

    <div>
      <h3>Build mkfs for fs data</h3>
      <p>A PERL script named makefsdata already exists!</p>
      <pre>
$ gcc makefsdata.c -o mkfs
      </pre>
    </div>

    <div>
      <h3>Setup Website</h3>
      <pre>
$ npm install && npm run dev
      </pre>
    </div>

    <div>
      <h3>Compile Website</h3>
      <pre>
$ npm run compile
      </pre>
    </div>

    <div>
      <h3>Compile Siimple CSS</h3>
      <pre>
$ npx siimple -c ./siimple.config.js -o ./src/assets/siimple.css
      </pre>
    </div>

    <div>
      <h3>Websocket Server for testing</h3>
      <pre>
$ node test-ws.js
      </pre>
    </div>



  </div>
</template>

<style>
@media (min-width: 1024px) {

}
</style>


